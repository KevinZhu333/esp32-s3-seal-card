# Milestone-one product contract

**Contract status:** Stable and approved for the bounded milestone-one
implementation on 2026-08-11.

Normative statements use stable IDs. Product changes require the approval flow
in `AGENTS.md`; implementation and review may not edit this contract.

## Goals and non-goals

The goal is one offline, synthetic, presentable seal-card journey on the
ESP32-S3-Touch-AMOLED-1.75C with deterministic state, gesture, timing, and dark
screen behavior.

It is not a launcher, task application, connectivity prototype, sensor-fusion
prototype, audio system, persistence layer, cloud client, or power benchmark.
All excluded items in `docs/idea.md` are intentional limitations.

## Terminology

- **UI startup (`t0`)** — the monotonic instant after the BSP/LVGL display has
  started and the initial black presentation has been committed.
- **Offer generation** — one uniquely numbered `OFFERED` interval. Events from
  another generation are stale.
- **Tap release** — one debounced short touch release accepted by the gesture
  adapter; a press, drag, or repeated bounce is not another release.
- **Valid double-tap** — two distinct tap releases in the same visible offer
  generation, separated by 50–500 ms, with the second release before the offer
  deadline.
- **Resolved outcome** — `FULFILLED`, `DECLINED`, or `EXPIRED`. `ABORTED` is not
  resolved because the same candidate returns to `READY`.
- **Dark** — a solid-black, no-dialogue presentation. It does not claim panel
  electrical sleep in this milestone.
- **Local fulfillment** — completion of only the synthetic offline flow; it is
  not a task, network, or backend write.

## Black-box inputs and outputs

Inputs are UI-start, candidate-ready, monotonic offer/timeout timer events,
debounced tap releases, a synthetic interruption event, and internal local
completion/requeue events. No network, microphone, IMU, call, DND, driving,
message, Bluetooth, or real-data input exists.

Outputs are a domain transition/snapshot and one of three presentations: black,
the fixed offer card, or the fixed “Sealed” confirmation. Diagnostic output is
limited to non-private state/event identifiers and errors.

## Stable requirements

### Product boundary — P

- **P-001:** The firmware shall support only the Waveshare
  ESP32-S3-Touch-AMOLED-1.75C.
- **P-002:** The milestone-one experience shall be ephemeral and shall contain
  no launcher, navigation, feed, history, badge, settings, search, or dialogue.
- **P-003:** The journey shall be fully offline and synthetic; it shall read or
  write no real task data and perform no network or external fulfillment work.
- **P-004:** No excluded capability listed in `docs/idea.md` shall be added as a
  convenience, stubbed runtime path, or hidden background feature.
- **P-005:** Demo implementation shall prefer deleting or reducing code over
  adding abstraction, indirection, generalized infrastructure, or speculative
  extensibility. Every nontrivial layer, queue, timer mechanism, or reusable
  framework shall be necessary for a current requirement and demonstrably
  simpler than a direct alternative; otherwise it shall be removed.

### Presentation and interaction — UI

- **UI-001:** In `OFFERED`, the visible card shall display exactly “3 open loops
  today” and “Double-tap to seal”.
- **UI-002:** The offer card shall be visible only for the current `OFFERED`
  generation; all non-offer states shall not show it.
- **UI-003:** A single tap shall produce no domain transition, confirmation,
  follow-up, or visible response.
- **UI-004:** A valid double-tap shall be accepted only while the same card
  generation is visibly `OFFERED`; taps before, after, or across offers shall do
  nothing.
- **UI-005:** After local acceptance/fulfillment, the display shall show exactly
  “Sealed” for 0.8–1.2 seconds and then become dark.
- **UI-006:** After timeout/decline, the display shall become dark without a
  negative message, prompt, or follow-up dialogue.
- **UI-007:** Dark output shall contain no visible widget or residual private
  content, and no UI shall expose a synthetic-interruption control.

### State transitions — FSM

- **FSM-001:** The domain state set shall be exactly `DRAFT`, `READY`,
  `OFFERED`, `ACCEPTED`, `DECLINED`, `ABORTED`, `FULFILLED`, and `EXPIRED`.
- **FSM-002:** The demo candidate shall be constructed as `DRAFT` and moved by
  an explicit candidate-ready event to `READY` before the offer timer fires.
- **FSM-003:** The offer-due event for the current ready generation shall move
  `READY → OFFERED`.
- **FSM-004:** A valid double-tap event for the current offer generation shall
  move `OFFERED → ACCEPTED` exactly once.
- **FSM-005:** An internal local-complete event shall move
  `ACCEPTED → FULFILLED`; `FULFILLED` shall mean only offline local completion.
- **FSM-006:** The current offer-timeout event shall move
  `OFFERED → DECLINED` when no earlier valid acceptance exists.
- **FSM-007:** A synthetic interruption shall move `OFFERED → ABORTED`; an
  internal requeue event shall return the same, unconsumed candidate
  `ABORTED → READY` and arm a new offer generation.
- **FSM-008:** `EXPIRED` shall exist as a terminal domain value but shall have no
  runtime event source in the milestone-one demo journey.
- **FSM-009:** Events invalid for the current state or carrying a stale
  generation shall cause no state transition and no UI decision.
- **FSM-010:** Once an offer generation leaves `OFFERED`, duplicate taps,
  callbacks, completion events, and timeout events shall not produce a second
  decision or outcome.
- **FSM-011:** UI presentation shall be derived from immutable state snapshots;
  widgets shall not determine or mutate domain state.

### Timing — TIM

- **TIM-001:** The first ready candidate shall enter `OFFERED` 3.0 seconds after
  UI startup (`t0`), with a physical scheduling target of ±0.25 seconds.
- **TIM-002:** The response deadline shall be 20.0 seconds after entry into
  `OFFERED`, with a physical scheduling target of ±0.25 seconds.
- **TIM-003:** A valid double-tap shall require two distinct release timestamps
  separated by at least 50 ms and at most 500 ms. A lone first tap shall expire
  without action after 500 ms.
- **TIM-004:** Ordinary application display auto-off shall be suspended while
  the 20-second offer is active; no dark timer may hide an unresolved offer.
- **TIM-005:** `FULFILLED` confirmation timing shall satisfy UI-005.
- **TIM-006:** `DECLINED` shall render dark within 0.5 seconds of its transition.
- **TIM-007:** Every resolved outcome shall render dark within 10 seconds of the
  resolving transition, including under delayed UI scheduling.
- **TIM-008:** Scheduling and gesture decisions shall use monotonic time and
  generation tokens. At the exact offer deadline, timeout wins; the second tap
  must carry a timestamp strictly earlier than the deadline.

### Ownership and concurrency — ARCH

- **ARCH-001:** The state machine shall be independent of LVGL, BSP/hardware
  drivers, FreeRTOS primitives, Wi-Fi, and concrete timer implementations.
- **ARCH-002:** Touch, hardware, and timer callbacks shall emit events through an
  input/event boundary and shall not directly transition state or change UI.
- **ARCH-003:** Every LVGL call shall run in the owning LVGL/UI context or under
  the official BSP display-lock contract; callbacks shall not call LVGL.
- **ARCH-004:** One serialized controller shall own transitions, offer
  generations, and decision latches, then publish snapshots for rendering.
- **ARCH-005:** No LVGL or touch callback shall block, sleep, allocate unbounded
  work, or perform network work.
- **ARCH-006:** Requeue, local completion, and stale-timer handling shall cross
  the same event boundary as external inputs rather than bypassing the reducer.

### Privacy and configuration — SEC

- **SEC-001:** Firmware, UI, logs, tests, and evidence shall not contain private
  task text; only the fixed synthetic copy and non-sensitive state names are
  allowed.
- **SEC-002:** Tracked files shall contain no credentials, tokens, private
  endpoints, authentication state, or generated `sdkconfig` values.
- **SEC-003:** Firmware and implementation work shall not change operator-owned
  host, router, SSID, DHCP/static-IP, access-point, or other network settings.
- **SEC-004:** Implementation and verification shall not flash, erase,
  repartition, or perform another destructive device action without separate
  explicit approval.

### Verification and acceptance — VER

- **VER-001:** The project shall compile with ESP-IDF 6.0.2 using managed
  `waveshare/esp32_s3_touch_amoled_1_75c` 3.0.0 and `lvgl/lvgl` 9.5.0.
- **VER-002:** Automated domain tests shall cover the normal
  `DRAFT → READY → OFFERED → ACCEPTED → FULFILLED` journey and exact-once
  resolution.
- **VER-003:** Automated tests shall cover timeout/decline,
  interruption/abort/requeue/re-offer, single taps, invalid-state taps,
  bounce/interval boundaries, duplicate decisions, stale generations, and the
  deadline boundary.
- **VER-004:** The implementation handoff shall include `git diff --check`, a
  complete tracked/untracked-file inspection, and a non-disclosing scan for
  secrets and generated build/configuration files.
- **VER-005:** Evidence shall distinguish inspection, compilation, automated
  simulation/tests, and physical-board observation; a build shall not be
  presented as proof of display, touch, or timing.
- **VER-006:** Without separately approved flash and physical observation, the
  highest honest milestone status is `Implemented / Unverified`, not
  `Verified`.

## End-to-end milestone-one journey

1. The display starts black; the synthetic candidate passes from `DRAFT` to
   `READY` and the three-second timer is armed at `t0`.
2. At approximately `t0 + 3 s`, the current timer event moves the candidate to
   `OFFERED`; the fixed card appears and remains visible for the response window.
3. Two valid releases while that exact card is offered resolve it once as
   `ACCEPTED`, then locally `FULFILLED`; “Sealed” appears for about one second
   and the display becomes black.
4. Alternatively, 20 seconds of ignoring resolves it as `DECLINED` and the
   display becomes black without dialogue.
5. Alternatively, a synthetic interruption passes through `ABORTED`, clears the
   card and gesture/deadline state, returns the same candidate to `READY`, and
   offers it again after three seconds.

## Frozen invariants and edge cases

- Both tap releases must belong to one still-visible offer generation. A tap in
  `READY` cannot become the first half of a later double-tap.
- A second release at exactly 50 ms or 500 ms is valid; below 50 ms is bounce,
  and above 500 ms starts no decision. A second release at the offer deadline is
  invalid.
- Captured monotonic timestamps, not queue arrival order alone, resolve a
  timeout/tap race. Stale timer or gesture events are ignored by generation.
- An interruption after acceptance, a timeout after acceptance, or repeated
  local completion does nothing.
- Requeue clears any pending first tap, timeout, confirmation timer, and prior
  decision latch before the next generation.
- Restarting the firmware resets the synthetic candidate and generation count;
  no outcome or history persists.
- If display initialization fails, firmware may report a non-sensitive error but
  shall not claim or fabricate the journey.
- The milestone intentionally does not exercise a runtime path into `EXPIRED`.
- Visual black is not evidence of electrical panel-off or low-power behavior.
- Simplicity is evaluated as contract compliance, not style: future-proofing is
  not a justification, and the smallest direct design that satisfies the
  current IDs is preferred.

## Measurable acceptance criteria

| Criterion | Required evidence |
| --- | --- |
| AC-M1-01 — contract build | A clean ESP-IDF 6.0.2 build resolves the exact versions in VER-001 without a vendored BSP. |
| AC-M1-02 — domain behavior | Automated tests pass for every path and boundary in VER-002 and VER-003. |
| AC-M1-03 — repository hygiene | VER-004 checks pass and the diff contains only the approved slice, attribution, tests, design truth, and handoff, with no avoidable complexity under P-005. |
| AC-M1-04 — physical presentation | After a separately approved flash, observed card copy, touch behavior, and timing meet UI-001–UI-007 and TIM-001–TIM-007. Until then this is unverified. |
| AC-M1-05 — architecture | Inspection shows P-005, ARCH-001–ARCH-006, and SEC-001–SEC-004 are satisfied with no forbidden runtime path or unjustified mechanism. |

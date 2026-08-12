# Product contract

**Contract status:** Milestone one was approved on 2026-08-11. The bounded
milestone-two electrical-dark extension and milestone-three WSS cloud-offer
extension were approved on 2026-08-12. All three are stable. Manually running
the M3 handoff authorizes only the implementation and local verification slice
defined here; it does not authorize deployment, network-setting changes,
credentials, hardware access, commit, or push.

Normative statements use stable IDs. Product changes require the approval flow
in `AGENTS.md`; implementation and review may not edit this contract.

## Goals and non-goals

The goal is one synthetic, presentable seal-card journey on the
ESP32-S3-Touch-AMOLED-1.75C with deterministic state, gesture, timing, and dark
screen behavior. M1 proves it offline, M2 adds one bounded terminal-output
experiment, and M3 replaces the automatic candidate with one authenticated WSS
offer from a tiny new endpoint and returns one one-bit outcome.

It is not a launcher, task application, general connectivity framework,
sensor-fusion prototype, audio system, persistence layer, production cloud
service, or general power, battery, sleep, or wake framework. M3 does not add
real task data, backend fulfillment, provisioning, reconnect, acknowledgement,
retry, outbox, multiple offers, deployment, or always-on behavior. All excluded
items in `docs/idea.md` are intentional limitations.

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
- **Dark** — a solid-black, no-dialogue presentation. By itself it makes no
  electrical-power claim.
- **Electrical dark** — terminal dark after the approved managed-BSP
  brightness-zero request, with a repeatable external board-input reduction
  satisfying AC-M2-04. It does not mean panel sleep, `DISPOFF`, rail-off, or MCU
  sleep.
- **Local fulfillment** — completion of the synthetic device interaction. It is
  not proof of WSS delivery,
  acknowledgement, task completion, or a backend write.
- **Offer admission** — acceptance of the one exact, complete M3 offer frame by
  the device adapter. Admission is the M3 timing anchor and may happen at most
  once per boot.
- **M3 run** — one boot, at most one Wi-Fi association attempt, one WSS
  connection attempt, one admitted offer, and one terminal decision or
  connection-loss outcome.
- **Unsent result** — an accepted/declined frame whose single send attempt did
  not succeed. Device state remains truthful and no retry or persistence is
  implied.

## Black-box inputs and outputs

M1/M2 inputs are UI-start, synthetic candidate-ready, monotonic offer/timeout
timer events, debounced tap releases, a synthetic interruption event, and
internal local completion/requeue events. M3 inputs add Wi-Fi/WSS lifecycle and
the one exact offer frame; no microphone, IMU, call, DND, driving, message,
Bluetooth, or real-data input exists.

Outputs are a domain transition/snapshot and one of three presentations: black,
the fixed offer card, or the fixed “Sealed” confirmation. M2 adds one
managed-BSP brightness-off request after `FULFILLED` or `DECLINED` reaches
terminal dark. M3 adds one best-effort exact accepted/declined frame. Diagnostic
output is limited to fixed non-private state/event names, `demo-1`, outcomes,
and bounded errors.

## Stable requirements

### Product boundary — P

- **P-001:** The firmware shall support only the Waveshare
  ESP32-S3-Touch-AMOLED-1.75C.
- **P-002:** The seal-card experience in every milestone shall be ephemeral and
  shall contain
  no launcher, navigation, feed, history, badge, settings, search, or dialogue.
- **P-003:** M1/M2 shall remain fully offline. M3's only network behavior shall
  be the approved one-off Wi-Fi/WSS synthetic offer/result path; every milestone
  shall read and write no real task data and perform no external fulfillment.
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
  `ACCEPTED → FULFILLED`; `FULFILLED` shall mean only device-local completion
  and shall not depend on network send success or acknowledgement.
- **FSM-006:** The current offer-timeout event shall move
  `OFFERED → DECLINED` when no earlier valid acceptance exists.
- **FSM-007:** A synthetic interruption shall move `OFFERED → ABORTED`; an
  internal requeue event shall return the same, unconsumed candidate
  `ABORTED → READY` and arm a new offer generation.
- **FSM-008:** `EXPIRED` shall exist as a terminal domain value with no M1/M2
  runtime source. In M3, loss of the only WSS connection after offer admission
  and before a decision shall move `READY → EXPIRED` or
  `OFFERED → EXPIRED` through a generic candidate-expired event.
- **FSM-009:** Events invalid for the current state or carrying a stale
  generation shall cause no state transition and no UI decision.
- **FSM-010:** Once an offer generation leaves `OFFERED`, duplicate taps,
  callbacks, completion events, and timeout events shall not produce a second
  decision or outcome.
- **FSM-011:** UI presentation shall be derived from immutable state snapshots;
  widgets shall not determine or mutate domain state.
- **FSM-012:** `EXPIRED` shall render dark, emit no accepted/declined decision,
  and be terminal for the M3 run. It shall not pass through `ABORTED`, requeue,
  or arm another offer.

### Timing — TIM

- **TIM-001:** In M1/M2, the first ready candidate shall enter `OFFERED` 3.0
  seconds after UI startup (`t0`), with a physical scheduling target of
  ±0.25 seconds.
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
- **TIM-009:** In M3, the three-second offer delay shall start from the captured
  offer-admission timestamp, not UI startup or WSS connection startup. The
  automatic startup candidate shall not run.

### Terminal display output — PWR

- **PWR-001:** Milestone two shall preserve the milestone-one card copy,
  states, transitions, gesture boundaries, offer and timeout timing, sealed
  confirmation, privacy boundary, and offline-only behavior.
- **PWR-002:** While the current journey is unresolved, especially while
  `OFFERED`, firmware shall not request terminal display power reduction.
- **PWR-003:** After `FULFILLED` confirmation ends or `DECLINED` renders dark,
  firmware shall request `bsp_display_backlight_off()` exactly once for the
  resolved run. Initial `DRAFT`/`READY` dark and interruption/requeue dark shall
  not trigger it.
- **PWR-004:** A failed brightness-off request shall leave the UI visually
  dark, produce at most one non-private diagnostic, and shall not retry,
  restart, or alter the domain result.
- **PWR-005:** Terminal electrical dark shall have no application wake path.
  Touches shall do nothing; reset or power cycle shall begin a new run.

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
- **ARCH-007:** Terminal display-output policy shall remain outside the pure
  domain reducer and shall be derived from the existing resolved state and dark
  presentation in the LVGL-owning UI path. No new domain state or event shall
  be added for milestone two.
- **ARCH-008:** Milestone two shall use only the existing managed BSP public
  API. It shall not import AXP2101 code, write PMU/charger registers, switch
  board rails, obtain private display handles, vendor or patch a BSP, replace
  display initialization, use panel `DISPOFF`, add a power task or manager, use
  LVGL-adapter sleep, or enter MCU light/deep sleep.
- **ARCH-009:** Wi-Fi and WSS callbacks shall do only bounded validation and
  emit bounded events/signals. They shall not call LVGL, transition the domain,
  send a decision, retry, reconnect, or allocate unbounded work.
- **ARCH-010:** The serialized application owner shall make any bounded WSS
  result-send attempt only after processing the controller's transition
  effects. No LVGL, touch, timer, Wi-Fi, or WSS callback shall perform it, and
  send failure shall not prevent or rewrite the recorded domain result.
- **ARCH-011:** Exact M3 message validation/encoding shall be a small,
  allocation-free pure-C boundary usable by host tests. It shall not add a
  general JSON model, generated protocol layer, or networking dependency to the
  domain reducer.

### WSS transport — NET

- **NET-001:** M3 shall make at most one operator-configured Wi-Fi station
  association attempt and one WSS connection attempt per boot. It shall not
  provision, scan for, choose, modify, or persist operator network settings.
- **NET-002:** The deployed device path shall accept only a configured
  `wss://` URI. Server authentication shall use the ESP certificate bundle;
  custom CA files, insecure TLS, certificate bypass, and plain public `ws://`
  are forbidden.
- **NET-003:** The WSS HTTP upgrade shall carry one configured bearer token.
  Missing configuration shall stop before connection with one bounded error;
  no credential value or private URI shall be logged.
- **NET-004:** Firmware shall use exact managed
  `espressif/esp_websocket_client` 1.8.0 with ESP-IDF 6.0.2. Automatic reconnect
  shall be disabled; no application reconnect loop shall exist.
- **NET-005:** Association, TLS, authentication, connection, or protocol failure
  before offer admission shall leave the screen dark, emit at most one bounded
  non-secret terminal diagnostic, and stop the M3 run.
- **NET-006:** Loss of the WSS connection after offer admission but before
  `ACCEPTED` or `DECLINED` shall enqueue the generic candidate-expired event
  required by FSM-008/FSM-012. It shall send no decision and perform no requeue,
  reconnect, retry, or dialogue.
- **NET-007:** On the same still-open WSS connection, firmware shall attempt
  exactly one accepted result after device-local `FULFILLED`, or exactly one
  declined result after `DECLINED`. A failed attempt shall be reported as
  unsent and shall not alter, retry, persist, or fabricate the domain outcome.
- **NET-008:** Endpoint closure after a successfully sent result is the expected
  terminal connection event and shall not replace the resolved device state.

### Fixed message protocol — MSG

- **MSG-001:** The endpoint-to-device application payload shall be exactly one
  complete UTF-8 text frame, no larger than 256 bytes, whose bytes are:
  `{"type":"offer","offer_id":"demo-1","open_loops":3}`.
- **MSG-002:** The only device-to-endpoint application payloads shall be exactly
  `{"type":"decision","offer_id":"demo-1","outcome":"accepted"}` and
  `{"type":"decision","offer_id":"demo-1","outcome":"declined"}`.
- **MSG-003:** Firmware shall admit only the exact MSG-001 bytes in one complete
  text frame, once per boot. Binary, fragmented/incomplete, oversized, repeated,
  differently formatted, extra-field, wrong-type, wrong-value, or otherwise
  unequal input shall not reach LVGL or the domain reducer.
- **MSG-004:** Firmware shall derive the existing visible copy locally. No task
  title, task body, follow-up text, user content, or arbitrary offer identifier
  shall cross this M3 protocol or be displayed, persisted, or logged.
- **MSG-005:** A valid outcome shall map to exactly one fixed MSG-002 frame.
  Duplicate controller events, connection events, callbacks, or terminal
  snapshots shall not produce another send attempt.

### Demo cloud endpoint — CLD

- **CLD-001:** Original endpoint code shall live under `cloud/`, run on Node.js
  24, depend directly only on exact `ws` 8.21.0, and commit its exact lockfile.
- **CLD-002:** The endpoint shall expose one WebSocket upgrade path, require an
  exact bearer token supplied only at runtime, and reject missing or incorrect
  authorization without revealing the configured value.
- **CLD-003:** On one authenticated connection, the endpoint shall send MSG-001
  once without an HTTP trigger, producer UI, task source, or dynamic content.
- **CLD-004:** The endpoint shall accept only one exact MSG-002 result, record
  only fixed offer ID `demo-1` and outcome in process memory/log output, then
  close the connection. Invalid or duplicate application messages shall be
  rejected without creating a result.
- **CLD-005:** The endpoint shall add no database, file history, queue, ORM,
  account system, dashboard, device registry, generic message bus, generated
  SDK, microservice, provider SDK, or cloud-provider abstraction.
- **CLD-006:** Local automated tests may use loopback `ws://`. Public hosting,
  DNS, TLS termination, public hostname, deployment, and cost-incurring actions
  require later separate approval; deployed device traffic must remain WSS.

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
- **SEC-005:** Wi-Fi SSID/password, WSS URI, firmware bearer token, and endpoint
  bearer token shall exist only in ignored local build/runtime configuration.
  Tracked files may define configuration names and validation but shall contain
  no usable default or example secret/private endpoint.
- **SEC-006:** Firmware, endpoint, tests, logs, screenshots, handoffs, and review
  packets shall never print or capture credentials, authorization headers,
  private endpoint values, generated `sdkconfig`, or authentication state.
- **SEC-007:** The ESP certificate bundle is the only approved server trust
  source. M3 shall add no tracked certificate/key, mutual TLS, device registry,
  credential store, or token rotation system.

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
- **VER-007:** “Electrical dark” may be reported only when external board-input
  measurement under AC-M2-04 shows a repeatable material reduction from the
  milestone-one black-only baseline. Source inspection, a successful call,
  logs, black pixels, build success, or internal telemetry are not power
  evidence.
- **VER-008:** If the AC-M2-04 measurement is performed and fails, milestone
  two shall be `Blocked`; implementation shall not add a second mechanism
  without a newly approved product decision.
- **VER-009:** Host tests shall cover exact offer validation, every rejected
  frame class in MSG-003, exact accepted/declined encoding, admission once,
  `READY`/`OFFERED` expiration, no decision on expiration, and unchanged
  gesture/timeout/exact-once behavior using production pure-C sources.
- **VER-010:** Node's built-in test runner shall exercise the real endpoint on
  loopback for authorization failure, one exact offer, accepted and declined
  receipt, invalid/duplicate rejection, terminal close, and no persistent
  result history. No general test framework is required.
- **VER-011:** A clean ESP-IDF 6.0.2 build shall resolve Waveshare BSP 3.0.0,
  LVGL 9.5.0, and `espressif/esp_websocket_client` 1.8.0 without vendoring or
  changing the selected hardware foundation.
- **VER-012:** Local implementation evidence may reach only
  `Implemented / Unverified`. Wi-Fi association, certificate validation, WSS,
  cloud/device exchange, physical presentation, and returned outcome remain
  unverified until deployment and a separately approved hardware run.
- **VER-013:** M3 verification shall include complete tracked/untracked and
  ignored-output inspection, `git diff --check`, exact dependency/lock review,
  and non-disclosing scans for credentials, private endpoints, generated
  configuration, forbidden-project material, and excluded infrastructure.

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

## End-to-end milestone-two extension

1. The milestone-one journey remains unchanged through its black terminal
   presentation.
2. When the success confirmation expires or decline becomes dark, the existing
   LVGL-owned render-change path makes one public BSP brightness-off request.
3. The display remains visually dark, touches do not wake it, and only reset or
   power cycle begins another run.
4. External board-input measurement determines whether the result earns the
   name “electrical dark”; the firmware does not measure or infer its own power.

## End-to-end milestone-three journey

1. The display starts black and the domain remains `DRAFT`; M3 does not create
   an automatic startup candidate.
2. Firmware makes its single operator-configured Wi-Fi association and WSS
   connection attempt. The endpoint authenticates the upgrade and sends the
   exact MSG-001 offer once.
3. The device admits that frame once, emits candidate-ready through the event
   boundary, moves `DRAFT → READY`, and shows the unchanged card three seconds
   after the captured admission timestamp.
4. A valid double-tap follows the unchanged
   `OFFERED → ACCEPTED → FULFILLED` path. The device attempts the exact accepted
   frame once, shows “Sealed” for about one second, and becomes terminal dark.
5. Alternatively, ignoring the card for twenty seconds moves to `DECLINED`,
   attempts the exact declined frame once, and becomes terminal dark without
   dialogue.
6. The endpoint records only `demo-1` plus the accepted/declined outcome and
   closes. There is no acknowledgement or second offer.
7. If WSS is lost after admission but before either decision, a generic expiry
   event moves `READY` or `OFFERED` to terminal `EXPIRED`; the device renders
   dark, sends no result, and stops without requeue or reconnect.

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
- M1/M2 intentionally have no runtime path into `EXPIRED`; M3 uses it only for
  connection loss after offer admission and before a decision.
- Visual black and a successful brightness call are not electrical-power
  evidence; only AC-M2-04 can establish the bounded electrical-dark claim.
- Initial `DRAFT`/`READY` dark and `ABORTED`/requeue dark must remain capable of
  showing the next offer and therefore cannot request terminal brightness off.
- Failure of the one-call M2 hypothesis is not authority to add a fallback,
  power framework, or broader hardware control.
- Simplicity is evaluated as contract compliance, not style: future-proofing is
  not a justification, and the smallest direct design that satisfies the
  current IDs is preferred.
- A malformed or repeated frame, connection loss before admission, result-send
  failure, or expected post-result close cannot become a second offer or change
  an already resolved result.
- Local loopback endpoint tests do not prove TLS, public WSS reachability,
  operator Wi-Fi association, or physical device behavior.

## Measurable acceptance criteria

| Criterion | Required evidence |
| --- | --- |
| AC-M1-01 — contract build | A clean ESP-IDF 6.0.2 build resolves the exact versions in VER-001 without a vendored BSP. |
| AC-M1-02 — domain behavior | Automated tests pass for every path and boundary in VER-002 and VER-003. |
| AC-M1-03 — repository hygiene | VER-004 checks pass and the diff contains only the approved slice, attribution, tests, design truth, and handoff, with no avoidable complexity under P-005. |
| AC-M1-04 — physical presentation | After a separately approved flash, observed card copy, touch behavior, and timing meet UI-001–UI-007 and TIM-001–TIM-007. Until then this is unverified. |
| AC-M1-05 — architecture | Inspection shows P-005, ARCH-001–ARCH-006, and SEC-001–SEC-004 are satisfied with no forbidden runtime path or unjustified mechanism. |
| AC-M2-01 — preserved journey | Existing milestone-one host tests pass unchanged in behavioral meaning, the clean ESP-IDF 6.0.2 build passes with the pinned components, and inspection finds no product, FSM, gesture, or timing expansion. |
| AC-M2-02 — bounded mechanism | The complete behavioral change is one terminal, UI-owned public-BSP brightness-off action using the existing render-change gate, plus one direct error report. Added state or another mechanism is a defect unless proven necessary for a current requirement. |
| AC-M2-03 — active offer | After separately approved board action, initial dark, the offer, double-tap success, confirmation, timeout, and terminal dark remain as previously observed; the full unresolved offer remains visible. |
| AC-M2-04 — electrical evidence | Using the same board, supply voltage, cable, instrument, ESP-IDF/component configuration, and settled sampling method, with firmware differing only by the reviewed M2 change, collect three 30-second M1 black-only samples and three 30-second M2 terminal-dark samples. Every M2 result shall be lower than every M1 result by more than the instrument's stated uncertainty, and the M2 mean board-input power shall be at least 5% lower than the M1 mean. Record raw values, units, instrument, setup, and arithmetic. |
| AC-M2-05 — honest result | If AC-M2-04 is unavailable, remain `Implemented / Unverified`; if it is performed and fails, report `Blocked`. Never relabel brightness zero as panel-off, sleep, or rail-off evidence. |
| AC-M3-01 — firmware behavior | Production pure-C host tests satisfy VER-009 and all pre-existing M1 gesture, timing, interruption, stale-generation, and exact-once tests remain behaviorally valid. |
| AC-M3-02 — endpoint behavior | `npm test` under Node.js 24 passes VER-010 using exact `ws` 8.21.0 and no extra runtime or test framework dependency. |
| AC-M3-03 — integrated build | A clean ESP-IDF 6.0.2 build satisfies VER-011 with compile-time configuration names present but no tracked operator values. |
| AC-M3-04 — boundary and hygiene | Inspection satisfies P-005, ARCH-001–ARCH-006, ARCH-009–ARCH-011, SEC-001–SEC-007, and VER-013; no deployment or external setting was changed. |
| AC-M3-05 — physical WSS journey | Only after separately approved deployment, local credential configuration, flash, and board/network use, observe one authenticated WSS offer, unchanged visible interaction, matching endpoint outcome, and DEC-031 disconnect behavior as applicable. Until then this is unverified. |

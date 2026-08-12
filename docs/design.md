# Architecture and implementation truth

## Status vocabulary

- **Required** — approved work not yet implemented.
- **Partial / Unverified** — incomplete implementation or incomplete evidence.
- **Implemented / Unverified** — code and non-hardware checks exist, but required
  physical evidence does not.
- **Verified** — the applicable acceptance evidence was actually observed.
- **Blocked** — progress requires a decision, authority, dependency, or
  environment change.

These labels apply to each row of the implementation-status table. They are not
inferred from a successful build.

## Foundational simplicity gate

`P-005` is an architectural constraint, not a style preference. Review starts
from deletion and direct control flow. A boundary, queue, timer layer,
abstraction, indirection, or reusable mechanism remains only when a current
requirement needs it and a smaller implementation cannot satisfy that need.
Future milestones and hypothetical reuse do not justify code in this demo.

## Implemented architecture

The firmware implements six narrow boundaries:

1. **Official BSP bootstrap** starts the managed Waveshare display/touch stack.
2. **Input adapters** in `main/main.c` capture 64-bit monotonic UI-start,
   tap-release, timer, and synthetic-interruption values and send them through a
   32-entry FreeRTOS queue. A bounded touch/timer handshake preserves captured
   release order at the offer deadline without calling FreeRTOS APIs inside a
   critical section. The synthetic seam is retained in the firmware but has no
   automatic, hardware, serial, or visible producer.
3. **Serialized controller** in `main/seal_controller.c` runs in one task and is
   the sole owner of gesture state, generation tokens, deadlines, decision
   latches, and domain dispatch.
4. **Pure domain reducer** in `main/seal_domain.c` accepts a state plus a domain
   event and returns a transition result. It contains only ISO C dependencies,
   with no LVGL, BSP, FreeRTOS, Wi-Fi, or concrete timer calls.
5. **Snapshot projector/mailbox** publishes immutable value snapshots through
   a one-entry overwrite queue; a slow renderer cannot become domain truth.
6. **LVGL-owned renderer** drains the mailbox from a 20 ms LVGL timer and
   creates only black, the offer, or “Sealed”. Initial setup runs under the
   managed BSP 3.0.0 display lock; subsequent LVGL calls stay in the LVGL-owned
   callback context.

Milestone two changes only the sixth boundary. After it renders a resolved
`FULFILLED` or `DECLINED` snapshot dark, the existing presentation-change gate
makes one public `bsp_display_backlight_off()` request and directly reports a
failed return without retrying. No network component, persistence layer, real
sensor source, audio path, or background fulfillment component exists.

## Seal-card state diagram

```mermaid
stateDiagram-v2
    [*] --> DRAFT
    DRAFT --> READY: candidate_ready
    READY --> OFFERED: current offer_due (+3 s)
    OFFERED --> ACCEPTED: valid current double_tap
    ACCEPTED --> FULFILLED: local_complete
    OFFERED --> DECLINED: current timeout (direct at deadline)
    OFFERED --> ABORTED: synthetic interruption
    ABORTED --> READY: requeue same candidate
    state EXPIRED
```

`ACCEPTED` and `ABORTED` are real, test-observable transitions even though the
controller immediately enqueues `local_complete` or `requeue`. Invalid and
stale events are self-transitions with no UI decision. `FULFILLED`, `DECLINED`,
and `EXPIRED` are terminal values; `EXPIRED` has no reducer event or milestone-
one runtime producer.

## Event flow

```mermaid
flowchart LR
    T["LVGL touch callback"] -->|"timestamped release + in-flight marker"| O["bounded producer-order handshake"]
    R["monotonic timer callback"] -->|"generation-tagged deadline"| O
    O -->|"zero-wait FIFO enqueue"| Q["bounded event queue"]
    I["synthetic interruption seam"] -->|"event + generation"| Q
    Q --> C["single serialized controller"]
    C --> G["gesture recognizer"]
    G --> F["pure domain reducer"]
    F --> S["immutable snapshot"]
    S --> M["latest-value UI mailbox"]
    M --> U["LVGL-owned renderer"]
```

Callbacks do constant, bounded work and use only zero-wait queue sends. A
callback queue drop increments a bounded diagnostic counter that the controller
task reports later, without exposing private data or falling back to direct
mutation. Controller-generated `candidate_ready`, `local_complete`, `requeue`,
and confirmation-expired events enter the same queue rather than bypassing
controller ordering.

One reusable, precreated `esp_timer` one-shot handle carries the current
generation-tagged scheduled event. A transition snapshot stops the prior
obligation; the following schedule effect, when present, updates and rearms the
same handle. `ESP_ERR_INVALID_STATE` from stopping an already inactive one-shot
is normal, while create/start/other stop failures are reported explicitly. If a
callback was already dispatched across a rearm, timestamp, generation, and
state/due validation make its event harmless.

Each snapshot contains only domain state, offer generation, presentation kind
(`DARK`, `OFFER`, or `SEALED`), and the sealed presentation's expiry when
applicable. The renderer never reads widgets to reconstruct state.

## LVGL ownership

- Managed BSP display/touch initialization occurs once at application startup;
  a null display or lock/timer failure stops before `UI_STARTED` is emitted.
- The full-card short-click callback timestamps and enqueues a release; it does
  not recognize the gesture, transition the domain, start network work, or
  change widgets.
- The renderer runs from the LVGL-owned timer that drains the snapshot mailbox.
  Initialization outside that task uses the official BSP display lock.
- Object creation, label changes, style changes, screen loads, and deletion all
  stay in that owner. Controller and timer tasks never call LVGL.
- The dark presentation cleans the screen and reapplies an opaque black
  background, leaving no card or confirmation object.

## Gesture handling

The controller recognizes releases only while its current snapshot is
`OFFERED`. The first release arms a 500 ms window without producing a domain
event or visible response. Releases under 50 ms from the first are treated as
bounce. A release from 50 through 500 ms emits exactly one current-generation
`double_tap`. A later release produces no immediate decision and may become a
new first release only if the same offer is still active.

Entering or leaving `OFFERED`, interruption, requeue, timeout, local completion,
and generation changes clear the pending first release. The controller closes a
generation's decision latch before publishing the resolving snapshot, so queued
duplicates cannot decide it twice.

## Timing design

- Use a 64-bit monotonic clock; never wall-clock time.
- Define `t0` only after the initial black UI is committed. Arm an offer-due
  event for `t0 + 3000 ms` carrying the ready/current generation.
- On `OFFERED`, record `deadline = entered_at + 20000 ms`, publish the offer,
  and arm the generation-tagged timeout on the single current timer.
- A second tap is eligible only when its captured timestamp is strictly earlier
  than the deadline. Touch capture sets an in-flight release under the adapter
  spinlock before its zero-wait queue send. The timer captures under the same
  spinlock: if it observes a same-generation in-flight release strictly before
  its due timestamp, it delegates timeout enqueue to that touch producer. The
  touch producer then sends release first and timeout second. If it observes no
  such release, any later capture is at or after the deadline. Queue APIs stay
  outside the critical section, callbacks do bounded work, and the serialized
  controller commits timeout directly with no grace period or settlement event.
  A release at the exact deadline remains invalid regardless of producer order.
- On `ABORTED`, cancel logically by advancing the generation, clear gesture and
  confirmation state, stop the current timeout, publish dark/ready, and rearm
  the same handle for another offer in 3 s. Generation/state checks also reject
  an event already queued or dispatched before rearm.
- On `FULFILLED`, publish `SEALED`, schedule a controller event for exactly 1 s,
  then publish `DARK` without changing the fulfilled domain result. The renderer
  also refuses to render an expired sealed snapshot if its mailbox drain was
  delayed.
- On `DECLINED`, publish `DARK` immediately. A 10 s watchdog invariant is a
  final cap, not the normal target.

Milestone one contains no display auto-off manager or ordinary dark timer.
`TIM-004` is therefore direct: the snapshot remains `OFFER` for the entire
unresolved `OFFERED` state, and only a resolved outcome can project dark.

## Testing strategy

`tests/CMakeLists.txt` builds the real reducer and controller sources as a small
host executable with no board dependency. Test names/comments trace to
`FSM-*`, `TIM-*`, `ARCH-*`, `UI-*`, `VER-*`, and `AC-M1-02`. The matrix covers:

- normal ready/offer/accept/local-fulfill exact-once flow;
- 20 s ignore/decline and immediate dark projection;
- interruption/abort/requeue/new generation/re-offer;
- single taps and taps outside `OFFERED`;
- 49/50/500/501 ms gesture boundaries;
- tap at the offer deadline;
- a second release strictly before versus exactly at the offer deadline;
- duplicate tap, timeout, completion, and interruption events;
- stale generation events and clearing a pending first tap; and
- snapshot mapping, fixed copy, sealed timing, unresolved-offer presentation,
  and dark output.

The ESP-IDF build proves integration and compile compatibility only. A
separately approved normal flash and two user-observed runs now provide
qualitative board evidence. Exact timing tolerances and physical gesture
boundaries remain uninstrumented; see `docs/reviews/physical-verification.md`.

## Current implementation status

| Area | Status | Evidence / truth |
| --- | --- | --- |
| Governance and product contract | Verified | Documents inspected in the bootstrap working tree; no firmware claim. |
| Official upstream selection | Verified | Commit, toolchains, managed versions, paths, and Apache-2.0 obligations recorded in `docs/upstream.md`. |
| Official baseline import | Implemented / Unverified | Authorized files were copied/adapted from the exact commit; Apache-2.0 license and attribution are present. |
| Domain reducer and controller | Implemented / Unverified | Real production sources pass host tests; physical scheduling is not implied. |
| LVGL card and dark presentation | Verified | The user observed initial black, exact offer copy, “Sealed”, outcome black, timeout black, and no residual or negative UI on the target board. |
| Gesture/timing behavior | Partial / Unverified | A valid physical double-tap resolved once, and one physical single tap did nothing while the offer stayed visible. Host boundaries pass, but exact physical 50/500 ms and timing tolerances were not instrumented. |
| ESP-IDF build | Implemented / Unverified | Clean ESP-IDF 6.0.2 compilation resolves managed BSP 3.0.0 and LVGL 9.5.0; compilation is not board evidence. |
| Automated tests | Implemented / Unverified | One CTest executable contains six named host suites; it compiles with strict warnings and passes against production reducer/controller sources. |
| P-005 simplicity review | Verified | Cycle-two independent review inspected the corrected tree and reported no actionable findings; the orchestrator validated the result. |
| Physical board boot | Verified | Commit `e046e2c` and the reviewed `20a699b-dirty` M2 application booted with ESP-IDF 6.0.2; CO5300, CST9217, and LVGL initialized without an application error or restart. |
| Physical display/touch/timing | Partial / Unverified | M1 and M2 success and timeout journeys were observed qualitatively. Numerical timing tolerances and physical gesture boundaries remain unmeasured. |
| Milestone-two terminal output | Implemented / Unverified | The five-line managed-BSP change passed independent review. Approved physical runs verified `AC-M2-03`, one BSP event per bounded resolved run, terminal-touch no-op, and reset/power-cycle brightness restoration. No input-power measurement was possible, so `AC-M2-04` and every electrical claim remain unverified. |

## Known gaps

- Exact ±0.25 s offer/timeout scheduling, the 0.8–1.2 s confirmation interval,
  sub-0.5 s decline rendering, and physical 50/500 ms gesture boundaries were
  not instrumented. The user observed the intended approximate timing and no
  visible anomaly.
- The official managed BSP dependency graph necessarily resolves board-level
  codec and USB components, but `COMPONENTS main` limits the build graph and the
  application has no audio, network, Bluetooth, OTA, sensor, or storage runtime
  path.
- Queue-capacity/drop handling, touch/timer producer ordering, and one-handle
  stop/rearm behavior compile but have not been stress-observed on FreeRTOS
  hardware.
- The internal interruption seam and controller path exist and are tested, but
  milestone one deliberately supplies no runtime producer or visible control.
- Milestone-two physical presentation was observed without a visible anomaly,
  but no inline USB power meter was available and no external board-input
  measurement was performed. Broader battery, sleep, wake, IMU, audio, and
  networking remain later decisions, not partial milestone-one or milestone-two
  work.

## Implemented milestone-two architecture

**Implemented / Unverified — code, independent review, and qualitative physical
presentation pass; comparative input power remains unverified.**

The design preserves the reducer, controller, queue, timer, snapshots, and
all milestone-one behavior. It adds no domain state, event, task, manager,
timer, wake source, generalized power abstraction, or test-only seam. When the
LVGL-owned renderer consumes `FULFILLED` after confirmation expiry or
`DECLINED` with presentation `DARK`, it renders black as it does now and makes
one public managed-BSP `bsp_display_backlight_off()` request. The existing
presentation-change guard supplies one-shot behavior; adding another flag is
unnecessary. Initial `DRAFT`/`READY` and `ABORTED`/requeue dark do not
trigger the request. A failed request is reported once without retry and
without changing the domain result.

```mermaid
flowchart LR
    S["Existing terminal snapshot"] --> B["LVGL owner renders black"]
    B --> O["One BSP brightness-off request"]
    O --> M["External board-input measurement"]
    O -->|"measurement unavailable"| U["Implemented / Unverified; no electrical claim"]
    M -->|"gate passes"| V["Electrical-dark evidence"]
    M -->|"gate fails"| X["Blocked; return to product decision"]
```

The approved candidate call sets CO5300 brightness to zero. It is not panel
sleep, panel `DISPOFF`, power-rail, MCU-sleep, or wake implementation. The
existing high-level BSP start path keeps its panel handle private; changing
that startup path simply to issue a stronger command is outside this bounded
hypothesis. The board schematic shows the display on shared `VCC3V3`, so
AXP2101 rail switching is explicitly excluded. Only external measurement
against the M1 black-only baseline can validate the electrical claim.

Implementation touches firmware only in the existing UI-owned output path. The
existing host suite remains behaviorally unchanged; creating a BSP mock,
extracting a helper solely for tests, or changing the state machine would cost
more complexity than the current requirement. External measurement comes only
after independent review and separate action-specific hardware approval.

The implementation changes only `main/main.c` by five production lines and
changes no test. The unchanged strict host suite and ASan/UBSan suite each pass
1/1, and a clean ESP-IDF 6.0.2 build resolves Waveshare BSP 3.0.0 and LVGL 9.5.0.
The final ELF/map links `bsp_display_backlight_off` from the managed BSP into
`main.c`. After independent review and explicit device approval, an
application-only flash at `0x10000` passed hash verification. User-observed
timeout and success runs verified the qualitative `AC-M2-03` journey without
visible truncation, flash, residual frame, or flicker. Monitored resolved runs
each emitted one BSP event, terminal touches produced no duplicate action, and
reset plus full power removal restored a normally visible offer. These
observations do not prove completed LVGL flush ordering under every timing
condition. No inline USB power meter was available, so `AC-M2-04` was not run
and no electrical claim is made.

## Spec-to-design traceability

| Requirement | Implemented element / evidence |
| --- | --- |
| P-001 | Official BSP bootstrap and upstream pin target only this board. |
| P-002 | Three-presentation renderer; no surrounding navigation component. |
| P-003 | Architecture contains no network, persistence, or real-data component. |
| P-004 | Scope audit plus complete diff/untracked-file review. |
| P-005 | The fixed settlement event, eight-slot timer pool, and unused snapshot policy/deadline fields were deleted; the remaining bounded handshake exists only for the frozen timestamp-order requirement. |
| UI-001 | `OFFER` snapshot/fixed-label renderer test plus exact physical copy observed. |
| UI-002 | State-to-presentation projection test for all eight states. |
| UI-003 | Controller tests plus one physical single tap with no visible response. |
| UI-004 | Gesture state/generation tests plus one accepted physical double-tap; physical boundary values remain uninstrumented. |
| UI-005 | `FULFILLED` timing test plus physically observed “Sealed” then black; exact duration was not instrumented. |
| UI-006 | `DECLINED` projection test plus physically observed timeout-to-black without dialogue. |
| UI-007 | Physically observed black output without residual UI plus no interruption widget/source scan. |
| FSM-001 | Pure enum/state definition and exhaustive transition tests. |
| FSM-002 | Construction plus explicit candidate-ready reducer test. |
| FSM-003 | Generation-tagged offer-due transition test. |
| FSM-004 | Current valid double-tap and exact-once tests. |
| FSM-005 | Queued local-complete transition and semantic naming inspection. |
| FSM-006 | Current timeout transition test. |
| FSM-007 | Interrupt, observable abort, queued requeue, and generation tests. |
| FSM-008 | Terminal enum/value test; source inspection confirms no runtime producer. |
| FSM-009 | Invalid-state and stale-generation table tests. |
| FSM-010 | Closed decision latch and duplicate-event tests. |
| FSM-011 | Snapshot mailbox/render boundary inspection and mapping tests. |
| TIM-001 | Monotonic UI-start/offer scheduling test plus approximately three-second physical observation; ±0.25 s remains uninstrumented. |
| TIM-002 | Recorded 20 s deadline/controller test plus approximately twenty-second physical observation; ±0.25 s remains uninstrumented. |
| TIM-003 | 49/50/500/501 ms and single-tap expiry tests. |
| TIM-004 | No auto-off path exists, and the physical offer remained visible for the unresolved timeout window. |
| TIM-005 | Confirmation-expired test plus approximate physical observation; the 0.8–1.2 s tolerance remains uninstrumented. |
| TIM-006 | Immediate decline-dark projection and physical transition observed; sub-0.5 s latency was not instrumented. |
| TIM-007 | Controller watchdog/cap assertion plus physical success and timeout outcomes visibly dark well within ten seconds. |
| TIM-008 | 64-bit timestamps, strict deadline comparison, source-level producer-order handshake, before/exact-deadline tests, and stale token tests. |
| ARCH-001 | Pure reducer headers/source have no platform dependencies; host build. |
| ARCH-002 | Callback source inspection shows bounded capture/order bookkeeping and zero-wait queue sends only. |
| ARCH-003 | LVGL-owner renderer and BSP-lock inspection. |
| ARCH-004 | Single controller ownership and immutable snapshot interface. |
| ARCH-005 | Callback inspection; no blocking/network symbols. |
| ARCH-006 | Internal events use the same serialized queue in tests/source. |
| SEC-001 | Fixed-copy assertions and non-disclosing repository/log scan. |
| SEC-002 | Ignore rules plus tracked/untracked secret/generated-config scan. |
| SEC-003 | Diff inspection confirms no operator/network configuration. |
| SEC-004 | The implementor performed no device action. The orchestrator later application-flashed only the reviewed M2 image at `0x10000` under explicit approval; no erase-all, bootloader, partition-table, NVS, or storage write occurred. |
| VER-001 | ESP-IDF 6.0.2 build output and dependency lock inspection. |
| VER-002 | Named normal-journey and exact-once automated tests. |
| VER-003 | Named negative, boundary, duplicate, stale, and requeue tests. |
| VER-004 | Recorded diff check, status/untracked list, and hygiene scan. |
| VER-005 | Structured handoff separates inspection/build/test/physical evidence. |
| VER-006 | M1 remains `Partial / Unverified` at exact timing boundaries. M2 remains `Implemented / Unverified`: qualitative `AC-M2-03` evidence exists, but `AC-M2-04` was unavailable. |
| PWR-001 | M2 is downstream of the unchanged snapshot/state machine and preserves the M1 journey and tests. |
| PWR-002 | The trigger requires resolved `FULFILLED`/`DECLINED` plus `DARK`; unresolved presentations never qualify. |
| PWR-003 | Existing renderer presentation-change gating supplies exactly-once control around one `bsp_display_backlight_off()` call; every bounded monitored resolved run emitted one BSP event and terminal touches emitted no duplicate. |
| PWR-004 | A direct return-code check logs one non-private error and has no retry or domain effect. No physical error occurred, so failure behavior remains unexercised on hardware. |
| PWR-005 | Design adds no application wake path; approved reset and five-second full power removal each restored a normally visible offer through existing BSP startup. |
| ARCH-007 | The action stays in `main/main.c` under the LVGL-owned rendering flow; reducer/controller interfaces remain unchanged. |
| ARCH-008 | Approved mechanism is the existing public BSP call only; every PMU, private-handle, custom-BSP, panel-off, task/manager, and sleep path is excluded. |
| VER-007 | No inline meter or raw reading was available. Build, logs, and visually successful terminal dark remain explicitly insufficient for an electrical claim. |
| VER-008 | No comparison was performed, so the milestone remains `Implemented / Unverified` rather than `Blocked`; a performed failing comparison would return to the orchestrator without fallback implementation. |

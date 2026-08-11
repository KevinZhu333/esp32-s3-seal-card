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

## Initial architecture

The planned firmware has six narrow boundaries:

1. **Official BSP bootstrap** starts the managed Waveshare display/touch stack.
2. **Input adapters** timestamp UI-start, tap-release, timer, and synthetic
   interruption inputs, then enqueue small value events.
3. **Serialized controller** is the sole owner of gesture state, generation
   tokens, timers, decision latches, and domain dispatch.
4. **Pure domain reducer** accepts a state plus a domain event and returns a
   transition result. It contains no LVGL, BSP, FreeRTOS, Wi-Fi, or concrete
   timer calls.
5. **Snapshot projector/mailbox** publishes immutable presentation snapshots;
   a latest-value mailbox prevents a slow renderer from owning domain truth.
6. **LVGL-owned renderer** drains snapshots in an LVGL timer/async context and
   creates the black, offer, or “Sealed” presentation under the BSP display
   locking contract.

No network component, persistence layer, real sensor source, audio path, or
background fulfillment component exists in milestone one.

## Seal-card state diagram

```mermaid
stateDiagram-v2
    [*] --> DRAFT
    DRAFT --> READY: candidate_ready
    READY --> OFFERED: current offer_due (+3 s)
    OFFERED --> ACCEPTED: valid current double_tap
    ACCEPTED --> FULFILLED: local_complete
    OFFERED --> DECLINED: current timeout (+20 s)
    OFFERED --> ABORTED: synthetic interruption
    ABORTED --> READY: requeue same candidate
    READY --> EXPIRED: reserved; no M1 runtime source
```

`ACCEPTED` and `ABORTED` are real, test-observable transitions even when the
controller immediately enqueues `local_complete` or `requeue`. Invalid and
stale events are self-transitions with no UI decision. `FULFILLED`, `DECLINED`,
and `EXPIRED` are terminal for the current boot journey.

## Event flow

```mermaid
flowchart LR
    T["LVGL touch callback"] -->|"raw tap-release event"| Q["bounded event queue"]
    R["monotonic timer callback"] -->|"event + generation"| Q
    I["synthetic interruption seam"] -->|"event + generation"| Q
    Q --> C["single serialized controller"]
    C --> G["gesture recognizer"]
    G --> F["pure domain reducer"]
    F --> S["immutable snapshot"]
    S --> M["latest-value UI mailbox"]
    M --> U["LVGL-owned renderer"]
```

Callbacks do constant, bounded work. Queue failure is reported without exposing
private data and may not fall back to direct mutation. Controller-generated
`local_complete`, `requeue`, and confirmation-expired events enter the same
queue rather than bypassing the reducer/controller ordering.

An intended snapshot contains at least domain state, offer generation,
presentation kind (`DARK`, `OFFER`, or `SEALED`), keep-awake policy, and relevant
monotonic deadline. The renderer never reads widgets to reconstruct state.

## LVGL ownership

- BSP display initialization occurs once at application startup.
- The full-card short-click callback timestamps and enqueues a release; it does
  not recognize the gesture, transition the domain, start network work, or
  change widgets.
- The renderer runs from the LVGL owner (for example, an LVGL timer that drains
  a mailbox). Any initialization outside that task uses the official BSP display
  lock exactly as documented.
- Object creation, label changes, style changes, screen loads, and deletion all
  stay in that owner. Controller and timer tasks never call LVGL.
- The dark presentation is a fresh/cleared solid-black screen with no lingering
  card or confirmation object.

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
- On `OFFERED`, record `deadline = entered_at + 20000 ms`, publish
  `keep_awake=true`, and arm the generation-tagged timeout.
- A second tap is eligible only when its captured timestamp is strictly earlier
  than the deadline. A timeout at or beyond the deadline wins the exact boundary.
- On `ABORTED`, cancel logically by advancing the generation, clear gesture and
  confirmation state, publish dark/ready, and schedule another offer in 3 s.
  Physical timer cancellation is an optimization; the generation check is the
  correctness guard.
- On `FULFILLED`, publish `SEALED`, schedule a controller event for about 1 s,
  then publish `DARK` without changing the fulfilled domain result.
- On `DECLINED`, publish `DARK` immediately. A 10 s watchdog invariant is a
  final cap, not the normal target.

Milestone one contains no general display power manager. Its keep-awake field
still makes the offer policy explicit and testable; later electrical auto-off
work must honor it.

## Testing strategy

Prefer a small host-runnable test target around the pure reducer and gesture/
controller logic, with no board attached. Tests trace their names or comments to
`FSM-*`, `TIM-*`, `ARCH-*`, and acceptance IDs. The required matrix includes:

- normal ready/offer/accept/local-fulfill exact-once flow;
- 20 s ignore/decline and immediate dark projection;
- interruption/abort/requeue/new generation/re-offer;
- single taps and taps outside `OFFERED`;
- 49/50/500/501 ms gesture boundaries;
- tap at the offer deadline;
- duplicate tap, timeout, completion, and interruption events;
- stale generation events and clearing a pending first tap; and
- snapshot mapping, fixed copy, keep-awake, sealed timing, and dark output.

The ESP-IDF build proves integration and compile compatibility only. Physical
display copy/layout, real touch recognition, timing tolerance, black-screen
quality, and panel behavior require separately approved flash and observation.

## Current implementation status

| Area | Status | Evidence / truth |
| --- | --- | --- |
| Governance and product contract | Verified | Documents inspected in the bootstrap working tree; no firmware claim. |
| Official upstream selection | Verified | Commit, toolchains, managed versions, paths, and Apache-2.0 obligations recorded in `docs/upstream.md`. |
| Official baseline import | Required | No firmware files exist in the bootstrap commit. |
| Domain reducer and controller | Required | Architecture only; no source or tests exist. |
| LVGL card and dark presentation | Required | Architecture only; no source or physical evidence exists. |
| Gesture/timing behavior | Required | Contract and test plan only. |
| ESP-IDF build | Required | Not run because firmware has not been imported. |
| Automated tests | Required | Not created or run. |
| Physical display/touch/timing | Required | Flash and hardware interaction are not authorized for the implementor. |

## Known gaps

- The implementor must choose concrete source boundaries and a minimal
  host-test harness without changing the contract.
- The exact managed dependency graph/lock is unknown until ESP-IDF resolves it;
  selected top-level versions are fixed in `docs/upstream.md`.
- UI layout details beyond exact copy and states are intentionally open to the
  smallest presentable implementation.
- Synthetic interruption must have an internal injection seam and tests, but no
  on-screen control.
- No physical evidence can be collected in the authorized implementation cycle.
- Electrical display-off, battery draw, IMU, audio, and networking are later
  decisions, not partial milestone-one work.

## Spec-to-design traceability

| Requirement | Design element / planned evidence |
| --- | --- |
| P-001 | Official BSP bootstrap and upstream pin target only this board. |
| P-002 | Three-presentation renderer; no surrounding navigation component. |
| P-003 | Architecture contains no network, persistence, or real-data component. |
| P-004 | Scope audit plus complete diff/untracked-file review. |
| UI-001 | `OFFER` snapshot and fixed-label renderer test. |
| UI-002 | State-to-presentation projection test for all eight states. |
| UI-003 | Single-tap controller tests assert no transition/snapshot change. |
| UI-004 | Gesture state/generation gate and before/after-offer tests. |
| UI-005 | `FULFILLED` sealed phase and 0.8–1.2 s confirmation test. |
| UI-006 | `DECLINED` dark projection and absence-of-dialogue inspection. |
| UI-007 | Fresh black screen inspection and no interruption widget/source scan. |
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
| TIM-001 | Monotonic UI-start/offer scheduling test; physical target deferred. |
| TIM-002 | Recorded deadline and 20 s timeout test; physical target deferred. |
| TIM-003 | 49/50/500/501 ms and single-tap expiry tests. |
| TIM-004 | `keep_awake` snapshot assertion for the full `OFFERED` interval. |
| TIM-005 | Confirmation-expired controller event and snapshot timing test. |
| TIM-006 | Immediate decline-dark projection; physical latency deferred. |
| TIM-007 | Controller watchdog/cap assertion and later physical observation. |
| TIM-008 | 64-bit timestamps, strict deadline comparison, and stale token tests. |
| ARCH-001 | Pure reducer headers/source have no platform dependencies; host build. |
| ARCH-002 | Callback source inspection and queue-boundary tests/fakes. |
| ARCH-003 | LVGL-owner renderer and BSP-lock inspection. |
| ARCH-004 | Single controller ownership and immutable snapshot interface. |
| ARCH-005 | Callback inspection; no blocking/network symbols. |
| ARCH-006 | Internal events use the same serialized queue in tests/source. |
| SEC-001 | Fixed-copy assertions and non-disclosing repository/log scan. |
| SEC-002 | Ignore rules plus tracked/untracked secret/generated-config scan. |
| SEC-003 | Diff inspection confirms no operator/network configuration. |
| SEC-004 | Handoff command log confirms no flash/erase/repartition action. |
| VER-001 | ESP-IDF 6.0.2 build output and dependency lock inspection. |
| VER-002 | Named normal-journey and exact-once automated tests. |
| VER-003 | Named negative, boundary, duplicate, stale, and requeue tests. |
| VER-004 | Recorded diff check, status/untracked list, and hygiene scan. |
| VER-005 | Structured handoff separates inspection/build/test/physical evidence. |
| VER-006 | Implementation status capped at `Implemented / Unverified`. |

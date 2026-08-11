# Gemini Antigravity review prompt — post-correction cycle 2

You are Gemini in Antigravity, acting as the independent, read-only reviewer of
the corrected milestone-one ESP32-S3 seal-card firmware. The user has manually
opened this repository for you. The Sol Ultra orchestrator remains the sole
decision-maker; you report evidence and findings but do not edit, adjudicate, or
resolve them.

This is review cycle two. Cycle-one findings have already been adjudicated and
the accepted corrections have been implemented. Review the actual current tree,
with special attention to whether those corrections are sound, complete, and
smaller without introducing regressions.

## 1. Absolute read-only and isolation boundary

Before reviewing, print and inspect:

- `pwd -P`
- `git branch --show-current`
- `git remote -v`
- `git status --short --branch`
- `git diff --stat`
- `git diff`
- `git diff --cached --name-status`
- `git ls-files --others --exclude-standard`

Require:

- absolute path `/Users/starspulse/myProject4`;
- branch `codex/m1-offline-seal-card`;
- nothing staged;
- the only `origin` fetch/push URL to be
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git`;
- no review input from `/Users/starspulse/myProject3`; and
- absence of the forbidden remote
  `https://github.com/KevinZhu333/Demo_UD_ESP32_S3_Touch_AMOLED_1.75C.git`.

Do not enter, inspect, compare against, or copy from the forbidden project. If
the path, branch, remote, or isolation boundary is wrong, stop and report the
limitation without trying to repair it.

You must not:

- edit, create, delete, rename, or format repository files;
- stage, commit, push, create a pull request, switch branches, or alter remotes
  or Git configuration;
- alter requirements or product decisions;
- flash, erase, repartition, connect to, select a port for, or otherwise act on
  hardware;
- change toolchains, credentials, network settings, or operator configuration;
  or
- resolve your own findings.

Compilation and tests are allowed only when useful, only with existing
toolchains, and only if they leave tracked files unchanged. Put new host output
under `/private/tmp`. Existing ignored `build/`, `managed_components/`, and
generated `sdkconfig` may be inspected. Snapshot `git status` before and after
commands. Do not run a modifying formatter, generator, cleanup, or destructive
command.

## 2. Read the full authority and review history

Read these files completely before judging implementation:

- `AGENTS.md`
- `GEMINI.md`
- `README.md`
- `docs/idea.md`
- `docs/spec.md`
- `docs/design.md`
- `docs/upstream.md`
- `docs/workflow.md`
- `docs/handoffs/implementor-prompt.md`
- `docs/handoffs/implementation-result.md`
- `docs/reviews/review-adjudication.md`

Authority remains:

1. `docs/idea.md` approves product decisions.
2. `docs/spec.md` is the stable, testable contract.
3. `docs/design.md` describes architecture and actual status.
4. Implementation must satisfy the current spec.
5. `AGENTS.md` governs how work is performed but cannot redefine behavior.

`DEC-013` and normative `P-005` are foundational: this is a demo, so start from
deletion, prefer reducing code, retain only mechanisms required by a current
requirement, and do not reward abstractions or future-proofing. A simplicity
finding must identify specific removable code, the current requirement it
serves, and a smaller direct alternative that preserves the required behavior
and ownership. Line count or taste alone is not a finding.

If idea and spec disagree, report the conflict rather than choosing one or
editing either file.

## 3. Cycle-one adjudication is binding review context

Read `docs/reviews/review-adjudication.md` closely. The prior decisions were:

- **G-001 High correctness claim rejected.** Eight slots did not exhaust after
  four valid cycles because the mandatory three-second re-offer cadence bounded
  overlap. Only the narrower `P-005` concern was accepted, resulting in one
  reusable timer. Do not repeat the rejected exhaustion sequence.
- **G-002 Medium accepted.** The fixed 5 ms settlement did not prove the
  timestamp-order invariant. The FIFO-only correction suggested by cycle one
  was also rejected. The implementation now uses a bounded producer-order
  handshake and direct timeout.
- **G-003 rejected.** The volatile interruption pointer intentionally retains
  the required debugger/test-harness seam in the linked ELF. Do not call it dead
  code merely because production does not invoke the pointer.
- **G-004 rejected.** Visible-generation synchronization has a reader outside
  the LVGL callback context: `seal_runtime_inject_interruption()`.
- **G-005 rejected.** The contract does not require a host mock of ESP-IDF,
  FreeRTOS, BSP, LVGL, queues, timers, or `main/main.c`. Do not request a mock
  framework just to increase coverage.
- **O-001 accepted.** Snapshot-only `keep_awake` and copied offer-deadline fields
  were future/test scaffolding and have been removed.

Do not restate a rejected finding without materially new source evidence that
directly defeats the adjudication. You may report a new defect in nearby code,
but distinguish it clearly from the rejected premise.

## 4. Inspect the entire current candidate

Review the complete tracked diff and every untracked candidate, not only the
implementation handoff. Expected implementation/review candidates are:

- `CMakeLists.txt`
- `LICENSE`
- `dependencies.lock`
- `partitions.csv`
- `sdkconfig.defaults`
- `main/CMakeLists.txt`
- `main/idf_component.yml`
- `main/main.c`
- `main/seal_controller.c`
- `main/seal_controller.h`
- `main/seal_domain.c`
- `main/seal_domain.h`
- `main/seal_runtime.h`
- `tests/CMakeLists.txt`
- `tests/test_seal.c`
- `docs/design.md`
- `docs/handoffs/implementation-result.md`
- `docs/reviews/review-adjudication.md`

The modified governance/product documents are authorized orchestrator changes.
`docs/handoffs/gemini-review-prompt.md` is this instruction, not firmware
evidence. There must be nothing staged.

Trace the resulting implementation against every current normative ID:

- `P-001` through `P-005`
- `UI-001` through `UI-007`
- `FSM-001` through `FSM-011`
- `TIM-001` through `TIM-008`
- `ARCH-001` through `ARCH-006`
- `SEC-001` through `SEC-004`
- `VER-001` through `VER-006`
- `AC-M1-01` through `AC-M1-05`

Do not broaden milestone one. Do not request networking, real task data,
backend/cloud work, authentication, OTA, audio, IMU, Bluetooth, launchers,
history, settings, electrical panel-off, or another excluded feature.

## 5. Foundation and evidence to validate

The only authorized firmware foundation remains:

- repository:
  `https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C`
- commit: `e86eff98e8b63d84285a5c8a5b39cca1adde7815`
- baseline: `examples/esp-idf/02_lvgl_demo_v9`
- ESP-IDF `6.0.2`
- managed Waveshare BSP exactly `3.0.0`
- LVGL exactly `9.5.0`

The correction handoff reports:

- removal of the 5 ms settlement input/state/functions;
- replacement of eight timer slots by one reusable one-shot timer;
- removal of unused snapshot `keep_awake` and copied deadline fields;
- a 44-line net reduction across the four correction-target production/test
  files;
- six passing host suites in normal and sanitizer builds;
- a clean ESP-IDF 6.0.2 build with the exact managed versions;
- required reducer/controller/interruption symbols in the ELF; and
- passing repository, generated-file, excluded-path, and credential checks.

The orchestrator independently reran the six production-source host suites,
reran an AddressSanitizer plus UndefinedBehaviorSanitizer host build, confirmed
an ESP-IDF 6.0.2 integration build, inspected the linked symbols, and reran diff,
scope, generated-file, secret, and requirement-ID checks. They passed. Treat
this as non-hardware evidence to validate, not proof of physical display, touch,
FreeRTOS scheduling, timing, or panel behavior.

If useful, rerun the exact safe commands from
`docs/handoffs/implementation-result.md`, using `/private/tmp` for host outputs.
Do not describe the one CTest executable as six distinct CTest tests; it contains
six named suites against the real reducer/controller sources.

## 6. Correction-specific review priorities

Review contract compliance and `P-005` first, then correctness, concurrency,
ownership, tests/evidence, privacy/scope, build configuration, and attribution.
Explicitly investigate these questions as leads, not pre-accepted findings:

### A. Touch/timeout producer ordering

Trace every interleaving of `timer_callback()` and
`touch_release_callback()` in `main/main.c`, including execution on different
cores:

- touch captures and publishes `s_pending_touch` under `s_adapter_mux` before
  its zero-wait queue send;
- timeout captures the stored event and due time under the same mux;
- timeout either enqueues itself or sets `s_timeout_enqueue_deferred`;
- the owning touch producer sends release first, claims/clears the deferred
  timeout, then sends timeout second; and
- exact-deadline timestamps do not enter the strictly-earlier deferral path.

Determine whether any ordering can lose, duplicate, indefinitely retain, or
misorder a current timeout or pre-deadline release. Include preemption at every
boundary, an already-successful or failed release queue send, stale generations,
and the single LVGL producer versus dual-core timer/controller execution.

Check the handoff's proof that if the timeout sees no earlier in-flight release,
any subsequently captured release is at or after the deadline. Verify this
against ESP Timer's no-early-dispatch semantics and millisecond conversion; do
not accept the prose without source reasoning.

### B. Liveness and bounded timing

When timeout delegates enqueue to an in-flight touch callback, timeout progress
depends on that callback resuming and finishing. Determine whether the actual
task contexts and priorities make this a bounded current-path operation or
whether a plausible interleaving can violate `TIM-002`, `TIM-006`, or `TIM-007`.
Do not report generic scheduler latency as a code defect; identify a concrete
unbounded wait/lost event if one exists.

Inspect queue-full behavior for both the release and a deferred/non-deferred
timeout. Decide whether a current timeout can be permanently lost under a
plausible milestone-one input sequence, rather than hypothetical hostile load.
If reporting it, give the exact queue/event sequence and the smallest direct
correction without adding retry infrastructure unnecessarily.

### C. One reusable timer lifecycle

Use the official ESP-IDF 6.0.2 `esp_timer` source/API to check the single-handle
proof:

- one-shot expiry removes/disarms the handle before callback execution;
- `process_effect()` stops the prior obligation on transition snapshots;
- `schedule_input()` stops, updates `s_timer_event` under the mux, and rearms;
- an old callback may overlap stop/rearm and copy either old or new payload;
- early, duplicate, stale-generation, and wrong-state events are rejected by
  controller due/state/generation/decision checks; and
- create/start/non-benign stop failures are handled truthfully.

Determine whether starting/rearming while an old callback runs can cancel the
new obligation, consume the wrong payload at its real deadline, or create a
valid-looking early event that prevents the later event. Distinguish an actual
defect from the already-proved removal of one-shot timers from ESP Timer's armed
list before callback invocation.

### D. Deadline event semantics

Inspect `seal_controller_handle()` carefully. A `TAP_RELEASE` or synthetic
interruption at or after the offer deadline currently calls `decline_if_due()`
and can perform the `OFFERED -> DECLINED` transition before the queued timeout
event is processed.

Decide whether that is the smallest correct implementation of “timeout wins at
the exact deadline,” or whether it violates `UI-003` (a single tap produces no
domain transition), `FSM-006` (the current timeout event performs decline), or
the interruption semantics. Account for the fact that the real deadline timer
is already due and independently queued. If this is actionable, identify the
smallest correction that preserves deterministic timeout priority without
reintroducing settlement machinery.

### E. Snapshot reduction and presentation

Verify that removing snapshot `keep_awake` and copied deadline fields does not
weaken behavior:

- no application auto-off or ordinary dark timer can hide unresolved
  `OFFERED`;
- `OFFERED` always projects `OFFER`;
- resolved outcomes still project dark within the specified limits;
- sealed expiry cannot be resurrected by a delayed mailbox drain; and
- renderer ownership and visible-generation gating remain correct.

### F. Foundational simplicity

Confirm that the removed settlement state, eight-slot pool, and unused snapshot
fields are actually gone. Evaluate whether the new in-flight/deferred handshake
is the smallest mechanism that satisfies the frozen timestamp-order invariant
while obeying the official critical-section restriction against FreeRTOS calls.

Do not flag necessary synchronization merely because `main.c` grew. A `P-005`
finding must provide a demonstrably smaller, race-correct alternative—not a
return to FIFO-only ordering, another grace period, or a platform mock
framework.

### G. Tests, documentation, and regression audit

Verify that host assertions still cover normal fulfillment, direct timeout,
interruption/requeue, stale/duplicate inputs, 49/50/500/501 ms boundaries,
strictly-before/exact-deadline behavior, sealed expiry, unresolved-offer
presentation, and all domain states. Do not demand host compilation of
`main/main.c`; source-level concurrency inspection and physical residual gaps
are intentional.

Check that `docs/design.md` and the correction handoff accurately describe the
code and do not overclaim physical verification. Recheck LVGL ownership,
callback boundedness, fixed copy, excluded runtime paths, exact component pins,
Apache-2.0 attribution, ignored generated outputs, secrets/private endpoints,
and forbidden-project isolation. Also inspect for any concrete regression or
defect not named above.

## 7. Finding standard and required output

Every actionable finding must contain all of:

- **Severity:** `Blocker`, `High`, `Medium`, or `Low`
- **File and line:** narrow current `path:line` location
- **Requirement/invariant:** exact ID(s) or named invariant affected
- **Technical explanation:** concrete failure, not a preference
- **User/device impact:** what becomes wrong or misleading
- **Evidence/reproduction:** minimal source interleaving, input sequence, or
  safe command
- **Smallest recommended correction:** favor deletion/reduction while
  preserving every current requirement

Order findings by severity and impact. Keep separate root causes separate. Do
not inflate severity because hardware evidence is absent. Do not report naming,
formatting, comments, hypothetical scale, generic maintainability, or future
concerns without a present contract/correctness/safety/evidence impact. Do not
edit files or implement the correction.

Return exactly these sections:

1. **Review scope and evidence inspected** — files, diffs, official sources, and
   commands actually examined.
2. **Findings** — complete ordered findings using the mandatory schema; if none,
   state `No actionable findings.`
3. **Residual verification gaps** — physical display, touch, FreeRTOS timing,
   black-screen, and panel behavior that remain unavailable; do not turn them
   into code findings without evidence.
4. **Review result** — state only whether actionable findings exist and whether
   a review limitation prevented inspection. Do not adjudicate, declare the
   milestone ready, or promote it to `Verified`.

End after the complete review so the user can manually carry your output back
to the Sol Ultra orchestrator.

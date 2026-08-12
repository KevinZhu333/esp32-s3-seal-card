# Gemini review adjudication

**Cycle-one date:** 2026-08-11

**Cycle-two date:** 2026-08-11

**Physical-evidence review date:** 2026-08-12

**Milestone-two review date:** 2026-08-12

**Milestone-two evidence-review date:** 2026-08-12

**Decision owner:** Sol Ultra orchestrator

**Latest review state:** No actionable milestone-one or milestone-two findings
remain. Milestone one is `Partial / Unverified` because exact physical timing
and gesture boundaries remain uninstrumented. Qualitative milestone-two
physical behavior now satisfies `AC-M2-03`; milestone two remains
`Implemented / Unverified` because `AC-M2-04` comparative input-power evidence
is unavailable.

This document evaluates Gemini's manually returned reviews against the current
`docs/idea.md`, `docs/spec.md`, implementation, host/build evidence, and the
foundational simplicity requirement `P-005`. Gemini did not edit the repository.
The orchestrator did not edit firmware or tests.

## Cycle-one decision summary

| Finding | Gemini severity | Adjudication | Action |
| --- | --- | --- | --- |
| G-001 — orphan timers exhaust eight slots | High | **Correctness claim rejected; P-005 subset accepted as Low** | Replace the pool with the smallest single-current-timer design, but do not claim the reported deadlock was reproduced. |
| G-002 — 5 ms timeout settlement is not a guarantee | Medium | **Accepted as Medium; proposed FIFO-only correction rejected** | Remove the heuristic and make timestamp capture/enqueue ordering deterministic before committing timeout directly. |
| G-003 — interruption pointer is unused | Low | **Rejected** | Retain the production interruption seam in the linked image. |
| G-004 — visible-generation lock is redundant | Low | **Rejected** | Preserve synchronization required by the externally callable interruption seam and cross-task diagnostics. |
| G-005 — host tests omit `main.c` | Low | **Rejected as a contract finding** | Do not add a FreeRTOS/LVGL mock framework; keep integration honestly unverified. |
| O-001 — snapshot-only policy fields | Low | **Orchestrator-added and accepted under P-005** | Delete `keep_awake` and the copied offer deadline from the UI snapshot; enforce the current behavior directly. |

## Detailed adjudication

### G-001 — uncancelled timers and slot exhaustion

**Decision:** Reject the High correctness finding and its reproduction. Accept
only a narrower Low `P-005` simplification issue.

Gemini's claimed four-cycle exhaustion omits the mandatory three-second delay
between re-offers. Valid runtime interruption cycles cannot create offers faster
than once every three seconds, while each stale offer timeout lives for twenty
seconds. Therefore at most seven offer-timeout timers can overlap. While the
candidate is `READY`, one additional offer-due timer can exist; after acceptance,
one confirmation timer can exist. These mutually exclusive state obligations
bound the pool at eight. Before the next re-offer would increase that count, the
oldest twenty-second timeout has fired and released its slot. Timeout-commit
scheduling occurs only at the current offer's deadline, by which point older
generation timeouts have already expired. The reported permanent `READY` or
`OFFERED` deadlock after four cycles is unsupported.

The implementation still uses an array scan, eight timer handles, per-slot
state, and a timer spinlock to represent a state machine that has only one
current timed obligation. After the new `P-005` mandate, that machinery is not
the smallest direct design. The correction cycle will collapse it to one
reusable one-shot timer that is stopped/rearmed as the current state obligation
changes. Generation/state checks must continue to reject an already-enqueued
stale event. This is a simplicity correction, not acceptance of Gemini's High
impact claim.

### G-002 — fixed timeout-settlement window

**Decision:** Accept the technical finding and Medium severity. Reject Gemini's
suggested reliance on FIFO alone.

`SEAL_TIMEOUT_SETTLE_MS == 5` merely increases the chance that a pre-deadline
tap already in flight reaches the controller before timeout commits. There is no
runtime guarantee that a producer cannot be preempted or delayed for more than
five milliseconds between timestamp capture and queue insertion/processing.
The reordered unit test inserts the tap immediately after the timeout and does
not prove the bound. This conflicts with the frozen invariant that captured
monotonic timestamps, rather than queue arrival order alone, resolve the race.
It also adds a second timeout event, two controller fields, and another timer
without establishing correctness, contrary to `P-005`.

Gemini's proposed direct timeout based only on the existing FIFO is not
accepted, because that would explicitly make correctness depend on queue
arrival order. The bounded correction must remove the settlement event and
make capture plus nonblocking enqueue ordering deterministic across the touch
and timer producers (or use an equally small mechanism with a concrete proof).
Once no earlier captured event can enter behind the timeout, direct serialized
timeout commit is valid. Exact-deadline releases remain invalid.

### G-003 — volatile interruption function pointer

**Decision:** Reject.

The pointer is not a speculative callable layer. `FSM-007` requires a synthetic
interruption seam without a visible producer. The volatile assignment provides
a live reference so linker garbage collection retains the otherwise uncalled
global function for a debugger/test harness. The linked ELF and map contain both
`s_interruption_seam` and `seal_runtime_inject_interruption`. Merely declaring a
non-static function does not guarantee retention under function-section garbage
collection. No correction is authorized for this finding.

### G-004 — visible-generation synchronization

**Decision:** Reject.

The review considered only the LVGL touch and render callbacks. It omitted
`seal_runtime_inject_interruption()`, which reads the visible generation through
the same helper and may be invoked outside the LVGL task. The adapter mux also
protects the callback-drop counter shared with the controller task. The state is
therefore not exclusively single-threaded LVGL state. The correction cycle may
reuse or simplify this synchronization while fixing producer ordering, but it
must not delete synchronization based on Gemini's stated premise.

### G-005 — lack of host coverage for `main/main.c`

**Decision:** Reject as an actionable contract finding.

`VER-002`, `VER-003`, and `AC-M1-02` require meaningful domain and controller
tests, which compile the real production reducer/controller sources and pass.
They do not require a host emulation of ESP-IDF, FreeRTOS queues/timers, the
managed BSP, or LVGL. Adding such a mock layer solely to test `main.c` would add
substantial demo-only test infrastructure and conflict with `P-005`. Runtime
integration remains truthfully `Implemented / Unverified`; physical scheduling,
display, and touch remain residual gaps. The accepted timer corrections still
require focused production-source inspection and ESP-IDF compilation, not a new
mock framework.

### O-001 — unused snapshot policy fields

**Decision:** Accept as a Low `P-005` finding added by the orchestrator's source
inspection.

`seal_snapshot_t.keep_awake` has no runtime consumer because milestone one has
no application auto-off manager. The design describes it as a field that later
power work must honor, which is precisely future-oriented scaffolding forbidden
by `P-005`. The snapshot's copied `offer_deadline_ms` is likewise unused by the
renderer; the controller's real deadline remains necessary. Both snapshot
fields and their scaffold-only assertions should be deleted. `TIM-004` is
satisfied directly: no ordinary auto-off or dark timer exists while the domain
is `OFFERED`, and the snapshot projects `OFFER` for that entire unresolved
state.

## Required correction boundary

The next Sol Extra High cycle is limited to:

1. removing the 5 ms settlement event/state and establishing deterministic,
   bounded producer timestamp/enqueue ordering before direct timeout commit;
2. replacing the eight-slot timer pool with one reusable current one-shot timer
   while preserving generation guards for already-enqueued stale events;
3. deleting the unused `keep_awake` and copied offer-deadline snapshot fields;
4. updating existing focused tests, `docs/design.md`, and the implementation
   handoff truthfully; and
5. rebuilding and rerunning hygiene checks without hardware or Git mutation.

No other refactor, feature, requirement change, host integration framework,
interruption-seam deletion, commit, push, staging, or device action is approved.

## Cycle-two post-correction adjudication

### Returned review result

Gemini inspected the complete corrected candidate and cycle-one adjudication,
reran the production reducer/controller host test target in `/private/tmp`, and
reported **No actionable findings**. Its post-command status showed no tracked
or staged mutation. It left physical display, touch, FreeRTOS timing, and panel
behavior explicitly unverified.

### Orchestrator validation

The orchestrator independently inspected the actual corrected working tree and
validated all accepted cycle-one corrections:

- the 5 ms settlement input, fields, functions, and tests are absent;
- touch and timeout producers use a bounded in-flight/deferred ordering
  handshake with FreeRTOS queue calls outside the critical section;
- one precreated one-shot `esp_timer` replaces the eight-slot pool;
- old/new callback payload interleavings remain guarded by due timestamp,
  generation, state, and decision checks;
- snapshot-only `keep_awake` and copied deadline fields are absent; and
- the retained interruption seam remains present in the linked ELF.

The orchestrator reran the six named host suites in normal and
AddressSanitizer/UndefinedBehaviorSanitizer configurations, confirmed the
ESP-IDF 6.0.2 integration build with managed BSP 3.0.0 and LVGL 9.5.0, inspected
official ESP Timer stop/start/callback semantics, confirmed required ELF
symbols, and reran diff, staged-file, requirement-ID, generated-file, excluded-
path, and credential checks. These non-hardware checks passed.

The cycle-two review's residual-gap text names a CST816T touch controller. That
name is factually corrected here: the selected official board/BSP uses
**CST9217**. This does not affect a finding or the valid conclusion that physical
touch behavior remains unverified.

The cycle-two prompt explicitly challenged the fact that an at/after-deadline
tap or interruption can cause the controller to apply the already-due timeout.
No finding was returned. The orchestrator agrees: such an input is never
accepted as a tap/interruption decision, produces only the mandatory timeout
outcome, and does not add a tap response or dialogue. No settlement machinery is
required.

### Final review decision

- No accepted **Blocker**, **High**, **Medium**, or **Low** findings remain.
- `P-005` correction review is complete and verified by independent inspection.
- `AC-M1-01`, `AC-M1-02`, `AC-M1-03`, and `AC-M1-05` have satisfactory
  non-hardware evidence.
- `AC-M1-04` and all physical display, touch, scheduling, black-screen, and
  panel claims remain **Required** and unverified.
- Overall milestone status remains **Implemented / Unverified**.
- The working tree is eligible for a feature-branch commit proposal only. No
  staging, commit, push, PR, merge, or hardware action is authorized until the
  user explicitly approves the applicable action.

## Physical-evidence documentation review

Gemini independently reviewed the post-commit documentation-only diff, including
the physical verification record, against `idea.md`, `spec.md`, and the supplied
evidence boundary. It confirmed repository isolation, the expected five-file
documentation scope, clean whitespace, and no firmware, tests, configuration,
dependency, generated-file, credential, endpoint, or device-identifier change.

### G-PHYS-001 — stale `VER-006` traceability wording

**Gemini severity:** Low

**Decision:** Accepted.

The `VER-006` row still said status was capped at `Implemented / Unverified`.
That accurately described the pre-flash condition but read as a current status
after authorized qualitative physical observation moved the milestone to
`Partial / Unverified`. The smallest correction now states both phases and
retains the uninstrumented measurement boundary. No behavior, requirement, or
evidence claim changed.

### Residual gaps

Gemini correctly treated the already disclosed exact timing tolerances,
physical 49/50/500/501 ms gesture boundaries, hardware stress/interleaving
coverage, and electrical panel-off/power state as residual gaps rather than new
findings. The orchestrator accepts that classification.

### Post-review decision

- No accepted Blocker, High, or Medium findings exist.
- The one accepted Low documentation finding is corrected.
- No firmware, tests, product decisions, or requirements changed after
  `e046e2c`.
- Qualitative board boot, visible success, single-tap, and timeout evidence is
  recorded; exact physical measurement gaps remain `Partial / Unverified`.
- The documentation-only diff is eligible for a commit proposal. Staging,
  commit, and push still require explicit user approval; no PR or merge is
  proposed.

## Milestone-two terminal-output review

### Returned review result

Gemini inspected the complete milestone-two candidate, including the five-line
firmware delta, governance and contract documents, implementation handoff,
managed-component manifests, dependency lock, build artifacts, and current
working-tree state. It independently rebuilt and ran the strict host suite and
the AddressSanitizer/UndefinedBehaviorSanitizer host suite in fresh temporary
directories. Both passed. Gemini reported **No actionable findings** and did
not modify or stage repository files.

The review confirmed the intended simplicity boundary: milestone two adds no
domain state, task, queue, timer, flag, BSP patch, hardware mock, sleep mode, or
wake path. The reviewed application delta remains the single public managed-BSP
brightness-off call and its fixed failure log at the existing terminal
presentation gate.

### Orchestrator adjudication

- Zero **Blocker**, **High**, **Medium**, or **Low** findings are accepted. No
  firmware correction cycle is authorized.
- Independent normal and sanitizer host-suite passes support the unchanged
  domain and controller behavior. The ESP-IDF build and ELF/map inspection
  support compilation and linkage only; they do not establish physical display
  or power behavior.
- The dependency record is reconciled to `espressif/esp_lcd_co5300` `2.1.0`, as
  resolved by `dependencies.lock`, the managed manifest, and build output. The
  earlier `1.0.1` documentation value was incorrect. This reconciliation does
  not change firmware, configuration, or dependencies.
- Gemini's statement that calling `render_dark()` before
  `bsp_display_backlight_off()` ensures there is no visible tearing or
  truncation is not accepted as proven evidence. The source proves only that
  the LVGL-owned UI context requests black before it requests brightness off;
  neither source inspection nor host execution proves that a complete black
  frame reaches the physical panel first. This is a physical observation gap,
  not an actionable code defect: the contract intentionally relies on the
  managed public BSP API, makes no panel-flush guarantee, and already requires
  physical verification of terminal presentation.
- The managed BSP's public brightness API may not expose every lower-level
  panel-I/O failure. Within the approved `ARCH-008` public-API boundary, that is
  an upstream observability limitation rather than a reason to add a private
  panel path, custom BSP, retry layer, or other demo complexity.
- The CO5300 reconciliation and the long-term cloud-to-device direction do not
  broaden this offline milestone. No network transport, authentication, cloud
  receiver, provisioning, or response outbox is authorized by this review.

### Review-closure decision

- Preserve the reviewed five-line firmware delta and the `P-005` simplicity
  boundary.
- Keep milestone two at **Implemented / Unverified**.
- At this implementation-review closure, `AC-M2-03` remained outstanding until
  controlled physical runs could observe success, timeout, single-tap behavior,
  terminal touch no-op, terminal dark behavior, and reset or power-cycle
  brightness restoration.
- `AC-M2-04` remains outstanding until comparative board-input measurements are
  collected and evaluated under the approved instrument-uncertainty rules.
- No staging, commit, push, PR, merge, flash, erase, partition write, or other
  device action is authorized by this adjudication. The next action requires
  separate, explicit user approval for the controlled physical test.

### Later physical-evidence state

After separate, explicit approval, the orchestrator application-flashed only
the reviewed M2 image and ran the controlled physical test recorded in
`docs/reviews/physical-verification.md`. The user observed the complete
qualitative `AC-M2-03` timeout and success journeys, single-tap no-op,
terminal-touch no-op, terminal dark without a visible anomaly, and reset plus
full-power brightness restoration. Bounded serial evidence recorded one
managed-BSP event per resolved run and no application error.

No inline USB power meter was available, so no comparative reading or result
exists. `AC-M2-04` remains Required and unverified; this is not a performed
failed comparison and therefore does not make M2 `Blocked`. Overall milestone
two remains **Implemented / Unverified**. This evidence update does not change
the no-findings implementation adjudication or authorize staging, commit, push,
PR, or merge.

## Milestone-two physical-evidence documentation review

### Returned review result

Gemini independently inspected the complete post-evidence candidate, confirmed
the required repository boundary and empty index, read the governing contract,
adjudication, physical record, implementation handoffs, five-line firmware
delta, and dependency records, and reran the unchanged host suite in a fresh
temporary directory. The suite passed 1/1. Its final status check matched the
initial candidate and it reported **No actionable findings**.

### Orchestrator adjudication

- Zero **Blocker**, **High**, **Medium**, or **Low** findings are accepted. No
  correction prompt or firmware cycle is authorized.
- The orchestrator independently rechecked the actual tree after the returned
  review: path, branch, `HEAD`, permitted remote, candidate names, untracked
  decision draft, empty index, whitespace, and the exact five-line
  `main/main.c` delta remain unchanged.
- No test, dependency, manifest, configuration, partition, build-structure,
  controller, reducer, or runtime-interface file changed during the evidence
  phase or review.
- Gemini correctly accepts the separation between tool observations, user
  observations, source/build facts, and the unavailable electrical
  measurement. `AC-M2-03` is Verified at its qualitative boundary without
  upgrading M1's exact physical timing or gesture boundaries.
- Gemini correctly accepts the physical black-frame wording: the observed
  absence of truncation, flash, residual frame, and flicker is useful bounded
  evidence, but it does not prove completed panel-flush ordering under every
  timing condition.
- Gemini correctly accepts one managed-BSP event per bounded resolved run,
  terminal-touch no-op, and reset/full-power restoration only at their stated
  observational boundaries. No electrical, panel-sleep, rail-state, or wake
  claim follows.
- Gemini's hygiene summary says no forbidden-project references exist. Taken
  literally, that sentence is inaccurate: `AGENTS.md` and the two manual
  handoff prompts intentionally name the forbidden path or remote to enforce
  isolation. Source and configuration scans confirm there is no import,
  dependency, copied implementation, or runtime reference. This wording issue
  in the returned report is not a repository finding and requires no change.
- CO5300 `2.1.0` remains consistent across the lock, managed component, build
  evidence, upstream record, design, and adjudication.

### Final milestone-two review decision

- Both milestone-two review passes have **No actionable findings**.
- The reviewed five-line firmware delta and `P-005` simplicity boundary remain
  accepted.
- `AC-M2-03` is **Verified** at its qualitative physical-presentation boundary.
- `AC-M2-04` remains **Required** and unverified because no suitable power
  meter or comparative readings were available.
- Overall milestone two remains **Implemented / Unverified**; it is neither
  electrically verified nor `Blocked` by a performed failed comparison.
- The complete feature-branch candidate is eligible for a commit-and-push
  proposal. No staging, commit, push, PR, merge, or `main` update occurs without
  separate explicit user approval.

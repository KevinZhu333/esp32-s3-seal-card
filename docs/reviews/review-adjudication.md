# Gemini review adjudication

**Cycle-one date:** 2026-08-11

**Cycle-two date:** 2026-08-11

**Physical-evidence review date:** 2026-08-12

**Milestone-two review date:** 2026-08-12

**Milestone-two evidence-review date:** 2026-08-12

**Milestone-three implementation-review date:** 2026-08-12

**Milestone-three correction-review date:** 2026-08-12

**Decision owner:** Sol Ultra orchestrator

**Latest review state:** No accepted Blocker, High, or Medium implementation
finding remains in M1, M2, or M3. The accepted M3 cycle-one corrections pass a
second independent review and orchestrator source adjudication. One additional
Low README status defect was corrected directly. M3 remains
`Implemented / Unverified`; deployment and `AC-M3-05` physical WSS evidence
remain separately unapproved and Required.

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

## Milestone-three implementation review — cycle one

### Returned review result

Gemini inspected the complete M3 candidate, the exact managed WebSocket client,
the endpoint and locks, and the governing documents. It independently passed
the eight-suite strict and sanitizer host executables and the six-test Node.js
24 loopback endpoint suite. It inspected the existing clean ESP-IDF build and
reported **No actionable findings** without changing the repository.

Those test and build observations are accepted at their stated non-hardware
boundaries. The no-findings conclusion is rejected. The orchestrator compared
the callback control flow with both resolved runtime implementations and found
the defects below.

### O-M3-001 — the mandatory keepalive pong terminates an active offer

**Severity:** High

**Affected:** `main/main.c` WebSocket data callback; `P-003`, `P-005`,
`TIM-002`, `NET-006`, `MSG-003`, `AC-M3-05`.

**Decision:** Accepted.

The selected `esp_websocket_client` 1.8.0 defaults a zero
`ping_interval_sec` to ten seconds and sends a PING while connected. The exact
Node `ws` 8.21.0 endpoint defaults `autoPong` to true. The managed client first
dispatches every received frame, including PONG, as `WEBSOCKET_EVENT_DATA`, and
only afterward clears its internal pong-wait state. The application sends that
opcode through offer admission; rejection then calls
`signal_transport_terminal_from_callback()`. After the offer has been admitted,
that path queues candidate expiry.

Consequently the selected client and selected endpoint deterministically create
a valid PONG at about ten seconds, and the current firmware misclassifies it as
an application protocol failure. A normal unresolved offer can become terminal
`EXPIRED` roughly seven seconds after appearing, before its frozen twenty-second
deadline. Gemini correctly observed that control frames do not pass offer
admission, but missed the terminal side effect of that rejection.

The smallest correction is to classify WebSocket control opcodes before the
application message boundary: PING/PONG must not enter offer admission or alter
domain state, while CLOSE follows the existing connection-loss path. Do not
disable keepalive, extend its interval, or add heartbeat machinery as a
workaround.

### O-M3-002 — rejected post-admission data reaches the reducer as expiry

**Severity:** Medium

**Affected:** `main/main.c` WebSocket data callback; `FSM-008`, `FSM-012`,
`NET-005`, `NET-006`, `MSG-003`.

**Decision:** Accepted.

The single admission function intentionally returns false for every malformed,
binary, fragmented, unequal, or repeated application frame. The outer callback
currently treats every false result as transport terminal. Before admission it
queues a harmless but still reducer-visible expiry event in `DRAFT`; after
admission it can move `READY` or `OFFERED` to `EXPIRED`. This contradicts
`MSG-003`, which says those inputs do not reach LVGL or the reducer, and broadens
`NET-006` from actual connection loss to rejected application data.

The correction must keep pre-admission protocol failure terminal and dark
without injecting a domain event. Once the one exact offer has been admitted,
later application frames must be rejected/ignored at the boundary without a
second offer, candidate expiry, UI mutation, or result mutation. This needs
direct classification, not a general parser or protocol state machine.

### O-M3-003 — critical network signals are latched before queue acceptance

**Severity:** Medium

**Affected:** `main/main.c` network callbacks and owner retry helper;
`ARCH-002`, `NET-005`, `NET-006`.

**Decision:** Accepted.

The adapter uses intentional zero-wait queue sends and explicitly acknowledges
that they may fail. However, `websocket_start_signaled` and
`expiry_signaled_generation` are set before their corresponding queue send is
known to have succeeded. A full queue can therefore permanently suppress the
only WSS-start signal, leaving a silent `DRAFT`, or suppress the existing owner
retry for candidate expiry, allowing a disconnected `READY`/`OFFERED` run to
continue toward offer or decline.

The correction must remain within the existing queue and owner loop. A failed
pre-admission network-ready signal should produce the existing bounded terminal
stop rather than a silent wait. An expiry generation must be considered
signaled only after its event was successfully queued; if the callback's
zero-wait send fails, the existing serialized owner check can retry as queue
space is drained. Do not add a task, queue, blocking callback send, timer,
connection manager, or generalized reliable-delivery layer.

### O-M3-004 — current architecture evidence contains stale contradictions

**Severity:** Low

**Affected:** `docs/design.md`, `docs/handoffs/implementation-result.md`;
`P-005`, `VER-012`, `VER-013`.

**Decision:** Accepted.

The design's M1/M2 boundary text and event diagram say the production synthetic
interruption seam is retained, while its M3 section and known-gaps section
correctly say that the runtime function/header/pointer were deleted. The test
matrix also repeats one single-tap bullet. Finally, the M3 trace row says source
and host tests cover platform terminal failure/result behavior even though the
host target does not compile `main/main.c`. Pure reducer/controller/protocol
coverage is real, and platform source/build inspection is real; they must not be
conflated.

Delete the duplicate/stale statements and describe each evidence class
truthfully. Do not restore the orphan seam or add platform mocks.

### Cycle-one decision

- Accepted findings: zero Blocker, one High, two Medium, and one Low.
- M3 is not eligible for deployment, physical WSS verification, commit, or
  push while these findings remain.
- The correction is limited to direct control-frame/application-frame
  classification, reliable use of the existing critical network signals, and
  truthful design/handoff cleanup.
- No product decision, requirement, endpoint feature, dependency, retry,
  reconnect, acknowledgement, persistence, provisioning, deployment, or test
  framework expansion is authorized.
- `AC-M3-05` remains Required. No real credential, operator-network change,
  deployment, device connection, flash, serial action, or hardware test is
  authorized by this adjudication.

## Milestone-three implementation review — cycle two

### Returned review result

Gemini inspected the complete corrected candidate, governing contract,
cycle-one adjudication, resolved WebSocket client and public transport opcodes,
endpoint, tests, and current ESP-IDF build evidence. It reran the eight-suite
strict and sanitizer host targets and the six-test Node.js 24 loopback suite.
It reported **No actionable findings** and changed no repository file.

The passing test/build observations are accepted only at their disclosed
boundaries. The orchestrator independently reran the same host and sanitizer
suites, observed all eight named tests, reran the Node suite with loopback-only
permission, checked the current ESP-IDF artifact and map, and reran whitespace,
generated-output, configuration-classification, forbidden-boundary, and
non-disclosing security checks. Those checks passed.

### Orchestrator validation of O-M3-001 through O-M3-004

- PING and PONG now return before application admission, and the resolved
  managed client continues its built-in control processing after the callback.
  CLOSE uses the single terminal gate. The ten-second keepalive remains enabled;
  no timing workaround or heartbeat layer was added.
- Pre-admission rejected application data wakes the existing owner with a
  platform-only `NETWORK_READY` input and stops terminal/dark. Post-admission
  application data returns at the boundary and cannot expire, readmit, or
  mutate the candidate.
- Failed network-ready and expiry sends release their reservations. The owner
  retries current expiry while draining the same queue and discards older
  non-expiry work for an admitted unresolved `READY`/`OFFERED` candidate.
- Design and result evidence now distinguish host-executed pure C from
  platform source/build inspection, and the deleted runtime interruption seam
  is consistent with the retained controller behavior/tests.

No correction added a task, queue, timer, reconnect, retry layer, parser,
connection manager, acknowledgement, persistence path, deployment mechanism,
platform mock, or broader product behavior.

### Corrections to Gemini's concurrency explanations

The no-findings result remains valid, but three statements in the returned
analysis are not accepted literally:

1. `SEAL_INPUT_NETWORK_READY` is not converted to `SEAL_DOMAIN_STALE` or sent
   through the reducer. `seal_controller_handle()` handles it directly as a
   platform no-op. The terminal owner then refuses WSS start and performs
   cleanup. The conclusion of no domain/LVGL mutation is correct; the stated
   path was not.
2. Disconnect-versus-controller ordering is not linearized by
   `decision_resolved`. Immediately before handling a dequeued event, the owner
   reads terminal/admission/state under `s_adapter_mux`. If terminal won the
   mux first, non-expiry work is discarded. If the owner won first, that
   already-dequeued event is the earlier operation; a callback that overlaps
   afterward may mark terminal, while the claimed event completes and
   `record_controller_state()` preserves any resulting decision. This is the
   defensible ordering point. Gemini's claim that every disconnect before
   `record_controller_state()` is caught by the earlier discard gate is false.
3. `finish_terminal_transport()` does not stop every initialized client handle;
   it stops a handle recorded as connected. Nevertheless, the review produced
   no reachable lasting post-terminal session: terminal established before the
   start reservation prevents start, while a start reservation that wins the
   mux is ordered before a later Wi-Fi/transport failure; the selected client
   has automatic reconnect disabled and its resolved error path sets
   `run = false` and exits. A physical FreeRTOS/network interleaving remains an
   honest `AC-M3-05` gap, not proof of a current defect.

These corrections prevent the review prose from becoming stronger evidence
than the source. They do not require firmware or test changes.

### O-M3-005 — README reports M3 as unimplemented

**Severity:** Low

**Affected:** `README.md`; `VER-012`, `VER-013`.

**Decision:** Accepted and corrected by the orchestrator.

The README's current-status row still said neither endpoint nor firmware
transport had been implemented. That was true at contract promotion but false
for the reviewed candidate. The smallest correction changes only that row to
`Implemented / Unverified`, names the existing endpoint/firmware/local checks,
and keeps deployment and physical WSS Required. No source of truth, firmware,
test, dependency, configuration, or behavior changed.

### Final M3 implementation-review decision

- `O-M3-001` through `O-M3-004` are corrected and independently reviewed.
- Zero accepted **Blocker**, **High**, or **Medium** findings remain.
- The one additional accepted **Low** status-document finding is corrected.
- M3 remains **Implemented / Unverified**. Local evidence satisfies the
  implementation boundaries of `AC-M3-01` through `AC-M3-04`; it does not
  establish deployment or `AC-M3-05`.
- Hosting provider, public hostname, DNS/TLS deployment, cost, real
  credentials, operator-network use, device configuration, flash, and physical
  WSS verification remain separate decisions/actions and are not authorized by
  this adjudication.
- The complete feature-branch candidate is eligible for an M3 implementation
  commit-and-push proposal. No staging, commit, push, PR, merge, deployment, or
  hardware action occurs without the applicable separate user approval.

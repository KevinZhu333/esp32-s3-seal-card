# Sol Extra High implementation prompt — milestone one

You are the manually opened implementation session for a standalone firmware
project. Work directly in the same saved local checkout; do not create a
worktree or another task.

Use:

- model: `gpt-5.6-sol`
- reasoning: `xhigh` (shown as Extra High)
- project path: `/Users/starspulse/myProject4`
- required branch: `codex/m1-offline-seal-card`

The Sol Ultra orchestrator remains the decision-making center. Implement only
the bounded offline milestone below and return a structured handoff. Do not
commit, push, create a pull request, invoke Gemini, or claim review/physical
verification.

## 1. Mandatory preflight before any write

1. Print `pwd -P` and require the exact result
   `/Users/starspulse/myProject4`.
2. Confirm the path is neither `/Users/starspulse/myProject3` nor any child of
   it. Do not read, copy, import, depend on, commit from, or otherwise use that
   project.
3. Run and inspect `git status --short --branch`,
   `git branch --show-current`, and `git remote -v`.
4. Require the current branch to be exactly
   `codex/m1-offline-seal-card` and the working tree to be clean at handoff
   start. Preserve any unexpected work and stop to report it rather than
   overwriting it.
5. Require the only `origin` fetch/push URL to be exactly
   `https://github.com/KevinZhu333/esp32-s3-seal-card.git`.
6. Confirm this forbidden remote is absent:
   `https://github.com/KevinZhu333/Demo_UD_ESP32_S3_Touch_AMOLED_1.75C.git`.
7. Inspect the existing file tree. If it contains an unexpected application or
   isolation is uncertain, stop without writing.

Do not change branches, remotes, Git configuration, network/operator settings,
or global toolchains.

## 2. Read the contract completely

Before implementation, read all of:

- `AGENTS.md`
- `docs/idea.md`
- `docs/spec.md`
- `docs/design.md`
- `docs/upstream.md`
- `docs/workflow.md`

Authority is idea → spec → design → implementation. `AGENTS.md` governs how
work is performed but cannot change behavior. If idea and spec disagree, or the
spec cannot be implemented without a product decision, stop and report the
conflict to the orchestrator. Do not repair it by editing the contract.

You must not edit `AGENTS.md`, `docs/idea.md`, `docs/spec.md`, `GEMINI.md`,
`docs/upstream.md`, `docs/workflow.md`, or this prompt. You may truthfully update
implementation-specific architecture/status/traceability in `docs/design.md`
and must write `docs/handoffs/implementation-result.md`.

## 3. Official baseline and dependency boundary

Use only this official source foundation:

- repository:
  `https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.75C`
- exact commit: `e86eff98e8b63d84285a5c8a5b39cca1adde7815`
- minimal baseline: `examples/esp-idf/02_lvgl_demo_v9`
- selected ESP-IDF: `6.0.2`
- managed Waveshare BSP: exact `3.0.0`
- LVGL: exact `9.5.0`

Fetch/inspect that exact commit without adding it as a Git remote. Import only
the minimal baseline paths authorized in `docs/upstream.md` into the project
root. Do not vendor the complete upstream repository, another example, or a
custom BSP. Do not use Brookesia, Xiaozhi, a launcher framework, or any file
from `myProject3`.

Adapt the component manifest to pin BSP `3.0.0` and LVGL `9.5.0` exactly. Remove
unused LVGL demo source/config where it is no longer needed; keep the smallest
official display/touch foundation. If component resolution creates
`dependencies.lock`, retain it for review as reproducible build metadata.
Never track `managed_components/`, `build/`, generated `sdkconfig`, firmware
binaries, logs, or other build products.

Copy the upstream Apache-2.0 `LICENSE` when redistributing/adapting upstream
files, retain applicable notices, mark adapted upstream files as modified, and
preserve origin/commit attribution. Report the actual source-to-local path map
in the result handoff. Do not install or modify a global toolchain; if ESP-IDF
6.0.2 is unavailable, record the exact blocker instead of substituting another
version.

## 4. Implement only milestone one

Build one offline, synthetic, presentable seal-card vertical slice satisfying
all `P-*`, `UI-*`, `FSM-*`, `TIM-*`, `ARCH-*`, `SEC-*`, and `VER-*`
requirements in `docs/spec.md`.

Required behavior, summarized without weakening the spec:

- Only the ESP32-S3-Touch-AMOLED-1.75C is supported.
- Start visually black. Construct one synthetic candidate as `DRAFT`, move it
  explicitly to `READY`, and move the current ready generation to `OFFERED`
  three seconds after UI startup.
- The only offer card copy is:
  - `3 open loops today`
  - `Double-tap to seal`
- The exact domain state set is `DRAFT`, `READY`, `OFFERED`, `ACCEPTED`,
  `DECLINED`, `ABORTED`, `FULFILLED`, and `EXPIRED`.
- Two distinct tap releases 50–500 ms apart, both in the same visibly
  `OFFERED` generation and with the second strictly before the deadline, move
  `OFFERED → ACCEPTED` exactly once.
- Queue an internal local-complete event for `ACCEPTED → FULFILLED`.
  `FULFILLED` means only local synthetic demo completion.
- Show exactly `Sealed` for 0.8–1.2 seconds after fulfillment, then render a
  clean solid-black screen.
- Twenty seconds without an earlier valid acceptance moves
  `OFFERED → DECLINED` and renders black without dialogue within 0.5 seconds.
- A synthetic interruption seam (not an on-screen control) moves
  `OFFERED → ABORTED`, then an internal event returns the same candidate to
  `READY`, clears old gesture/timer/decision state, advances the generation,
  and re-offers it after three seconds.
- `EXPIRED` is modeled as a terminal value but has no milestone-one runtime
  producer.
- Single taps, bounce, invalid-state taps, taps across offers, stale timers,
  and duplicate events produce no decision. At the exact deadline, timeout
  wins.
- Keep the offer visibly awake for its full 20-second interval. Every resolved
  outcome must be visually dark within ten seconds.
- No private task text is displayed or logged. Only the fixed synthetic copy
  and non-sensitive state/event names are allowed.
- There is no launcher, navigation, feed, history, badge, settings, search,
  dialogue, Wi-Fi, WebSocket/HTTP, cloud/backend write, outbox, authentication,
  OTA, Notion, real task data, audio, transcription, extraction, IMU idle
  detection, call/DND/driving/message input, Bluetooth, or A2DP.

For this milestone, dark means visually solid black; do not add panel-power or
battery work.

## 5. Architecture constraints

- Keep the domain reducer pure and independent of LVGL, hardware/BSP drivers,
  FreeRTOS primitives, Wi-Fi, and concrete timer implementations.
- Use one serialized owner for state transitions, offer-generation tokens,
  gesture state, and the exact-once decision latch.
- Touch, timer, synthetic input, and controller-generated actions cross a
  bounded event boundary. Callbacks do constant work and never directly mutate
  domain or UI state.
- Keep every LVGL call in its owning UI context (or the official BSP lock
  contract during initialization). A practical minimal design is a
  controller-to-UI snapshot mailbox drained by an LVGL-owned timer.
- Derive rendering from immutable snapshots; widgets are never domain state.
- Use 64-bit monotonic timestamps and generation-tagged events. Correctness must
  not depend on successful physical cancellation of an old timer.
- Never perform network work, blocking waits, or unbounded work in an LVGL or
  touch callback.
- Make the smallest direct implementation. Do not build a framework for later
  milestones.

## 6. Tests and verification

Add meaningful automated tests for the state machine and gesture/controller
logic. Prefer a small host-runnable target that needs no board and exercises
real production sources. At minimum, run tests covering:

- normal `DRAFT → READY → OFFERED → ACCEPTED → FULFILLED` and exact-once
  resolution;
- timeout/decline/dark behavior;
- interruption/abort/requeue/new generation/re-offer;
- single and invalid-state taps;
- 49, 50, 500, and 501 ms gesture boundaries;
- the exact offer deadline;
- duplicate tap, timeout, completion, and interruption events;
- stale generations and pending-tap clearing; and
- snapshot mapping, fixed copy, keep-awake, sealed, and dark presentation.

Use requirement IDs in test names, comments, or a nearby test matrix. Run the
host tests and the applicable ESP-IDF 6.0.2 build. Dependency download within
the existing toolchain is allowed; global installation or toolchain mutation is
not. Do not flash, erase, repartition, open a serial monitor, or otherwise act
on hardware.

Before stopping:

1. Run the applicable automated tests and record the exact commands/results.
2. Run a clean applicable `idf.py build` with ESP-IDF 6.0.2 and record the
   version and result. If the environment blocks it, report the blocker and do
   not claim success.
3. Run `git diff --check`.
4. Inspect `git status --short`, tracked changes, and all untracked files.
5. Perform a non-disclosing scan for credentials, tokens, private endpoints,
   authentication state, generated `sdkconfig`, managed components, binaries,
   logs, and build outputs. Report categories/results without printing any
   sensitive value.
6. Inspect the complete diff against the assigned requirement IDs and remove
   only your own accidental/generated files without using destructive broad
   cleanup commands.

A build does not verify display, touch, timing, or hardware. Without physical
evidence, use `Implemented / Unverified` at best.

## 7. Required documentation handoff

Update `docs/design.md` truthfully with the actual source boundaries, event/UI
ownership, tests, status, and known gaps. Do not mark physical behavior
`Verified`.

Create `docs/handoffs/implementation-result.md` with this structure:

1. **Outcome and honest status**
2. **Implemented requirement/acceptance IDs**
3. **Files changed and why**
4. **Official upstream import map, attribution, and resolved dependency
   versions**
5. **Architecture/ownership summary**
6. **Checks run** — exact commands and pass/fail results
7. **Checks not run and reasons**
8. **Evidence classification** — inspection, compilation, automated tests, and
   physical board listed separately
9. **Security/generated-file inspection**
10. **Remaining gaps, risks, or specification questions**
11. **Final `git status --short --branch` summary**

Do not stage, commit, push, create a PR, alter remotes, flash hardware, change
requirements, or prepare the Gemini review prompt. Stop after a concise
structured handoff so the user can manually return to the Sol Ultra
orchestrator.

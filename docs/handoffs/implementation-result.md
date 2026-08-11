# Milestone-one correction cycle 1 result

## 1. Outcome and honest status

**Implemented / Unverified.** All three accepted cycle-one corrections are
implemented. The real reducer/controller host suite, focused sanitizer build,
and clean ESP-IDF 6.0.2 build pass. No device action or physical observation
occurred, so display, touch, scheduling, timing, and black-screen behavior are
not verified.

The corrected slice traces primarily to `P-005`, `FSM-006`, `FSM-009`,
`FSM-010`, `FSM-011`, `TIM-002`, `TIM-004`, `TIM-008`, `ARCH-002`,
`ARCH-004`, `ARCH-005`, `VER-001`–`VER-006`, and `AC-M1-01`–`AC-M1-05`.

## 2. Accepted adjudication items completed

- **G-002 / correction A:** deleted `SEAL_TIMEOUT_SETTLE_MS`, the timeout-
  commit input, controller pending/commit state, and the settlement functions.
  Timeout now commits directly after the production adapters deterministically
  order a captured pre-deadline release ahead of the deadline event.
- **G-001 P-005 subset / correction B:** replaced the eight handles, slot scan,
  per-slot state, and timer spinlock with one precreated reusable `esp_timer`
  one-shot carrying the current scheduled event. No claim is made that Gemini's
  rejected four-cycle exhaustion was reproduced.
- **O-001 / correction C:** deleted snapshot-only `keep_awake` and copied
  `offer_deadline_ms`. The controller's real offer deadline remains. `TIM-004`
  is direct because no application auto-off/dark timer exists and unresolved
  `OFFERED` always projects `OFFER`.
- The retained interruption pointer and visible-generation synchronization were
  not removed. No platform mock framework or unrelated refactor was added.

## 3. Exact correction files and line-count reduction

- `main/main.c` — deterministic producer-order handshake, one timer handle,
  explicit stop/rearm/error handling: 417 to 446 lines (`+29`).
- `main/seal_controller.c` — direct timeout and reduced snapshot/controller
  state: 351 to 317 lines (`-34`).
- `main/seal_controller.h` — deleted settlement input/state and snapshot-only
  fields: 102 to 96 lines (`-6`).
- `tests/test_seal.c` — removed the impossible timeout-then-predeadline-release
  sequence and scaffolding-only assertions; retained direct timeout and strict-
  before/exact-deadline coverage: 475 to 442 lines (`-33`).
- `docs/design.md` — corrected architecture, proof, status, traceability, and
  physical gaps.
- `docs/handoffs/implementation-result.md` — this correction-cycle handoff.

No file was deleted. The four correction-target production/test files decreased
from 1,345 to 1,301 lines, a net reduction of 44 lines.

## 4. Ordering and timer-lifecycle proof

### Producer ordering

ESP-IDF 6.0.2 explicitly says not to call FreeRTOS APIs from a critical
section, so the adapter does not put `xQueueSend()` under `portMUX`. Instead:

1. The LVGL touch callback captures timestamp and visible generation, then
   publishes that release as in-flight while holding `s_adapter_mux`.
2. It releases the mux and performs a zero-wait FIFO send.
3. The timer callback captures under the same mux. If the current timeout sees
   a same-generation in-flight release strictly earlier than its stored due
   timestamp, it stores its captured timeout as deferred and returns.
4. That touch callback sends its release first, claims any deferred timeout
   under the mux, then sends timeout second. If no earlier release is in flight,
   any later touch capture is at or after the deadline.

Thus producer preemption cannot place an already captured pre-deadline release
behind the deadline timeout. At the exact deadline the strict comparison does
not defer timeout, and either event directly declines. All queue sends use zero
wait; callbacks have bounded branches and no domain or LVGL mutation.

### One current timer

One handle is created before the controller and UI start. Every transition
snapshot stops the prior obligation; an immediately following schedule effect,
when present, stores the new event/due timestamp and rearms that same handle.
Stopping an inactive one-shot (`ESP_ERR_INVALID_STATE`) is normal. Create,
start, and other stop failures are logged explicitly and return failure rather
than claiming success.

If an old callback crossed rearm, it either copied the old event and fails the
generation/state guard, or sees the new event and must also pass its due-time
check. An early event is ignored; a valid or duplicate event remains protected
by current state, generation, and the decision latch. No timer is allocated per
event and no scheduler layer was added.

## 5. Checks run and exact results

Mandatory preflight passed:

```sh
pwd -P
git status --short --branch
git branch --show-current
git remote -v
git diff --stat
git ls-files --others --exclude-standard
git diff --cached --stat
git diff --cached --name-status
```

Result: exact path `/Users/starspulse/myProject4`, branch
`codex/m1-offline-seal-card`, only the permitted `origin`, expected reviewed
dirty tree, forbidden remote absent, and empty index.

Clean host configure/build/CTest passed; one CTest executable contains six
named suites:

```sh
cmake -S tests -B /private/tmp/seal-card-host-correction.o5OJHz -DCMAKE_BUILD_TYPE=Debug
cmake --build /private/tmp/seal-card-host-correction.o5OJHz --clean-first --parallel
ctest --test-dir /private/tmp/seal-card-host-correction.o5OJHz --output-on-failure
```

Result: `1/1` CTest passed; all six named suites passed against the real
`main/seal_controller.c` and `main/seal_domain.c`.

Focused AddressSanitizer/UndefinedBehaviorSanitizer configure/build/CTest
passed without a new installation:

```sh
cmake -S tests -B /private/tmp/seal-card-sanitizer-correction.yoi2Jm -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
cmake --build /private/tmp/seal-card-sanitizer-correction.yoi2Jm --clean-first --parallel
ctest --test-dir /private/tmp/seal-card-sanitizer-correction.yoi2Jm --output-on-failure
```

Result: `1/1` CTest passed with AppleClang 21.0.0.

Final clean ESP-IDF build passed:

```sh
source /Users/starspulse/.espressif/v6.0.2/esp-idf/export.sh
idf.py fullclean
idf.py build
```

Result: ESP-IDF 6.0.2 resolved 21 locked dependencies including managed
Waveshare BSP 3.0.0 and LVGL 9.5.0; application and bootloader built. The image
is `0xa0ac0` bytes with 92% of the 8 MB application partition free. The first
sandboxed configure attempt failed only because macOS denied the component
manager's `sysctl` process query; the approved unsandboxed final run performed a
successful `fullclean` and build. No toolchain was installed or changed.

Linked-symbol inspection passed:

```sh
/Users/starspulse/.espressif/tools/xtensa-esp-elf/esp-15.2.0_20251204/xtensa-esp-elf/bin/xtensa-esp32s3-elf-nm -g build/offline_seal_card.elf | rg 'seal_runtime_inject_interruption|seal_controller_handle|seal_domain_reduce'
```

Result: all three required symbols remain in the ELF.

Repository checks passed:

```sh
git diff --check
git status --short --branch
git diff --cached --name-status
git remote -v
git ls-files --others --exclude-standard | sort
git status --short --ignored
git ls-files --others --ignored --exclude-standard
git check-ignore -v build managed_components sdkconfig
```

Result: no whitespace error, nothing staged, remote unchanged, and every
tracked/untracked candidate accounted for.

## 6. Checks not run and why

- No flash, erase, repartition, port selection, device connection, or serial
  monitor: prohibited without separate approval.
- No physical display copy/layout, touch-release, timing tolerance, black-screen
  quality, keep-visible, panel, or power observation: no hardware action was
  authorized.
- No host FreeRTOS/BSP/LVGL/queue/timer mock: explicitly rejected by the
  adjudication and unnecessary for `VER-002`/`VER-003`.
- No Gemini/Antigravity invocation or new review prompt: outside implementor
  authority.

## 7. Evidence classification

- **Inspection:** complete authority chain/adjudication, correction sources,
  ESP-IDF 6.0.2 timer and critical-section API documentation/source, build
  configuration, dependency lock, symbols, file inventory, and hygiene scans.
- **Compilation:** clean strict host build, sanitizer host build, and clean
  ESP-IDF 6.0.2 ESP32-S3 build passed.
- **Automated tests:** six named host suites passed in normal and sanitizer
  builds against production reducer/controller sources.
- **Physical board:** not run. There is no display, touch, real scheduling,
  timing, dark-screen, or power evidence.

## 8. Security and generated-file inspection

Non-disclosing high-confidence credential/assignment/private-key scans found no
match. Private/loopback endpoint scans found no match. `main/` and `tests/`
contain no Wi-Fi, HTTP/WebSocket, Bluetooth/A2DP, OTA, authentication, audio,
sensor, Notion, private-task, forbidden-project, or persistence path.

The complete ignored-file inventory contains 1,999 files under `build/`, 7,017
under `managed_components/`, and the one generated `sdkconfig`; unexpected
ignored paths: zero. No generated directory, `sdkconfig`, firmware binary, ELF,
map, or log is tracked. `dependencies.lock` remains intentional reproducibility
metadata. Operator/network settings and credentials were not changed.

## 9. Remaining gaps or blockers

- Physical layout, touch classification, producer scheduling, timing targets,
  black-screen quality, and unresolved-offer visibility remain unverified.
- Queue-full/drop handling and the one-handle callback/rearm interleavings have
  source-level guards and compile evidence but no FreeRTOS hardware stress
  observation.
- Post-correction independent review belongs to the orchestrator/user workflow.
- No idea/spec conflict or implementation blocker remains in this correction.

## 10. Final `git status --short --branch`

Nothing is staged, committed, or pushed. The final dirty tree remains the
reviewed milestone implementation plus orchestrator governance, prompt, and
adjudication documents:

```text
## codex/m1-offline-seal-card
 M AGENTS.md
 M GEMINI.md
 M README.md
 M docs/design.md
 M docs/handoffs/implementor-prompt.md
 M docs/idea.md
 M docs/spec.md
 M docs/upstream.md
 M docs/workflow.md
?? CMakeLists.txt
?? LICENSE
?? dependencies.lock
?? docs/handoffs/gemini-review-prompt.md
?? docs/handoffs/implementation-result.md
?? docs/reviews/review-adjudication.md
?? main/
?? partitions.csv
?? sdkconfig.defaults
?? tests/
```

## 11. Precommit whitespace correction addendum

Status remains **Implemented / Unverified**. The correction changed exactly
`main/CMakeLists.txt`, `main/idf_component.yml`, `main/seal_domain.c`,
`main/seal_domain.h`, `main/seal_runtime.h`, `sdkconfig.defaults`, and
`tests/CMakeLists.txt`: one redundant final blank line was removed from each,
with no content-line, token, configuration, test, or behavior change. Each now
ends with exactly one LF after its final content line.

Pre/post no-index diffs showed only the single deleted terminal blank line in
each of the seven files. `git diff --check` exited 0 without output; all 18
untracked-file `git diff --no-index --check /dev/null <file>` checks exited 1
without output. Non-disclosing credential and private-endpoint scans found no
match; forbidden-project references remain only in governance/handoff prompts
that prohibit their use and are absent from implementation/configuration.
Ignored/generated inspection found only `build/`, `managed_components/`, and
generated `sdkconfig`, with none tracked. The index and remote remained
unchanged. Host, sanitizer, and ESP-IDF builds were intentionally not rerun
because compiled tokens and behavior did not change; physical display, touch,
scheduling, timing, black-screen, panel, and power evidence remains unverified.

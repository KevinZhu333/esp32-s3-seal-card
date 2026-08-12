# Sol Extra High implementation prompt — M2 terminal electrical dark

You are the manually opened implementation session for the standalone
ESP32-S3 seal-card project. Work directly in the user's existing checkout; do
not create a worktree, subagent, or another task.

Use:

- model: `gpt-5.6-sol`
- reasoning: `xhigh` (Extra High)
- project path: `/Users/starspulse/myProject4`
- required branch: `codex/m2-electrical-dark`

The Sol Ultra orchestrator remains the decision-making center. The user approved
the milestone-two contract promotion, and manually pasting this prompt
authorizes only the bounded firmware slice below. Do not implement any adjacent
power feature. Do not stage, commit, push, create a pull request, invoke Gemini,
flash, erase, repartition, connect to hardware, or open a serial monitor.

Foundational rule: this is a demo. Prefer deleting or reducing code over adding
abstraction, indirection, flags, helpers, generalized infrastructure, mocks, or
future-proofing. The expected production delta is a few direct lines in the
existing UI renderer. If the contract cannot be met that simply, stop and
report the conflict instead of expanding the design.

## 1. Mandatory isolation and working-tree preflight

Before any write:

1. Print `pwd -P`. Require exactly `/Users/starspulse/myProject4`; confirm it is
   neither `/Users/starspulse/myProject3` nor a child of that forbidden path.
2. Run and inspect:
   - `git branch --show-current`
   - `git remote -v`
   - `git status --short --branch`
   - `git diff --stat`
   - `git diff`
   - `git diff --cached --name-status`
   - `git ls-files --others --exclude-standard`
3. Require branch `codex/m2-electrical-dark`. The only `origin` must be
   `https://github.com/KevinZhu333/esp32-s3-seal-card.git` for fetch and push;
   the forbidden old remote must be absent. Do not alter branches, remotes, Git
   configuration, or history.
4. Require an empty index. Preserve the orchestrator's expected governance-only
   candidate:
   - `docs/design.md`
   - `docs/idea.md`
   - `docs/spec.md`
   - `docs/upstream.md`
   - `docs/handoffs/implementor-prompt.md`
   - untracked `docs/handoffs/m2-decision-draft.md`
5. Stop before writing if any other tracked modification or untracked file is
   present, or if the checkout, branch, origin, index, or candidate differs.

## 2. Read the active contract before implementation

Read completely:

- `AGENTS.md`
- `docs/idea.md`
- `docs/spec.md`
- `docs/design.md`
- `docs/upstream.md`
- `docs/workflow.md`
- `docs/handoffs/m2-decision-draft.md`
- this prompt

Then inspect the current `main/main.c`, relevant seal headers, existing tests,
component manifest/lock, and current M1 physical evidence. The active slice is
DEC-014–DEC-020, P-005, PWR-001–PWR-005, ARCH-003, ARCH-007–ARCH-008,
SEC-001–SEC-004, VER-001, VER-004–VER-008, and AC-M2-01–AC-M2-05.

If `docs/idea.md` and `docs/spec.md` conflict, if the public BSP call is not
available in the pinned managed component, or if meeting a requirement needs a
broader mechanism than authorized below, stop and report the specification or
foundation problem. Do not edit the contract to solve it.

## 3. Implement only the approved one-call slice

Preserve the complete M1 state machine, controller, snapshots, queue/timer
ordering, gestures, text, timing, UI, and tests.

Implement the smallest direct terminal-output action in the existing
LVGL-owned rendering flow:

1. Initial `DRAFT`/`READY` dark, unresolved `OFFERED`, and
   `ABORTED`/requeue dark must not request brightness off.
2. When a `FULFILLED` snapshot's one-second `SEALED` presentation naturally
   changes to `DARK`, render black and request
   `bsp_display_backlight_off()` once.
3. When `DECLINED` naturally changes from `OFFER` to `DARK`, render black and
   request `bsp_display_backlight_off()` once.
4. Use the renderer's existing presentation-change gate as the exactly-once
   control. Do not add a power flag, domain field, state, event, effect, helper,
   task, queue, timer, manager, callback, interface, or reusable abstraction
   unless you first stop and demonstrate why the existing gate cannot satisfy
   the contract.
5. Check the BSP return value directly. On failure, emit one concise,
   non-private error, remain visually black, and do not retry, restart, recover,
   or alter domain state.
6. Add no application wake path. Do not call backlight-on; ordinary reset or
   power cycle relies on the existing BSP startup.

Do not:

- change `main/seal_domain.*`, `main/seal_controller.*`, or their public
  interfaces;
- add or modify state-machine tests merely to manufacture M2 coverage;
- extract production logic solely so a host test can call it;
- add a BSP mock or compile `main/main.c` into the host suite;
- change component versions, `dependencies.lock`, partitions,
  `sdkconfig.defaults`, build structure, or toolchains;
- import or adapt `01_AXP2101` or any other donor code;
- write AXP2101/PMU/charger registers or switch a board rail;
- obtain or expose a private panel handle, replace display initialization,
  vendor/patch the BSP, call panel `DISPOFF`, or deinitialize/reinitialize the
  panel;
- add LVGL adapter pause/auto-sleep, ESP-IDF power management, light/deep sleep,
  touch/button/IMU wake, battery telemetry/UI, audio, networking, storage, real
  data, authentication, OTA, launcher, settings, or history; or
- add firmware measurement, test modes, compile-time switches, or internal
  telemetry for the later external-power comparison.

Do not edit `AGENTS.md`, `docs/idea.md`, `docs/spec.md`, `docs/upstream.md`,
`docs/workflow.md`, `GEMINI.md`, or product decisions. Preserve unrelated work.

## 4. Verification without hardware

Use only the already installed toolchains and dependencies. Do not install or
modify anything globally.

1. Inspect the complete tracked and untracked candidate. Demonstrate that the
   firmware delta is confined to the existing renderer and contains no excluded
   mechanism. Report production line additions/deletions; reduce it further if
   a direct equivalent exists.
2. Run the unchanged strict host suite from a fresh temporary directory:

   ```sh
   m2_host_dir="$(mktemp -d /private/tmp/seal-card-m2-host.XXXXXX)"
   cmake -S tests -B "$m2_host_dir" -DCMAKE_BUILD_TYPE=Debug
   cmake --build "$m2_host_dir" --clean-first --parallel
   ctest --test-dir "$m2_host_dir" --output-on-failure
   ```

3. Run the unchanged host suite with AddressSanitizer and
   UndefinedBehaviorSanitizer from a second fresh temporary directory:

   ```sh
   m2_sanitizer_dir="$(mktemp -d /private/tmp/seal-card-m2-sanitizer.XXXXXX)"
   cmake -S tests -B "$m2_sanitizer_dir" -DCMAKE_BUILD_TYPE=Debug \
     '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' \
     '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
   cmake --build "$m2_sanitizer_dir" --clean-first --parallel
   ctest --test-dir "$m2_sanitizer_dir" --output-on-failure
   ```

4. Run a clean ESP-IDF 6.0.2 build using the existing installation:

   ```sh
   source /Users/starspulse/.espressif/v6.0.2/esp-idf/export.sh
   idf.py fullclean
   idf.py build
   ```

   Confirm the build resolves the existing managed Waveshare BSP 3.0.0 and
   LVGL 9.5.0 without changing lock/config files. Inspect the final ELF or map
   to confirm `bsp_display_backlight_off` is linked into the application.
   Compilation is not display or power evidence.
5. Run `git diff --check`. Because it omits untracked files, run
   `git diff --no-index --check /dev/null <file>` separately for every untracked
   text file; expected clean new-file status is 1 with no diagnostic, while a
   status greater than 1 is failure.
6. Inspect `git status --short --ignored`, tracked files, and the complete diff
   for credentials, tokens, private endpoints, generated `sdkconfig`, build
   products, excluded paths, forbidden-project material, and unintended
   configuration. Use non-disclosing scans; never print secrets.
7. Finish by rechecking absolute path, branch, origin, empty index, complete
   status, and exact diff. Do not stage anything.

Do not flash, erase, repartition, select a serial port, connect to a board,
monitor serial output, or attempt AC-M2-03/AC-M2-04. Those require later,
action-specific user approval after implementation inspection and independent
Gemini review.

## 5. Truthful documentation and structured return

Update only `docs/design.md` for actual architecture/status truth. Keep the
approved design and M1 evidence, but change M2 from `Required` to
`Implemented / Unverified` only if code and all applicable non-hardware checks
pass. Record the exact tiny mechanism, files, checks, and remaining physical
presentation/power gaps. Do not claim electrical dark, panel-off, sleep, or
lower power.

Replace `docs/handoffs/implementation-result.md` with a concise M2 handoff; do
not append or reproduce the full M1 evidence history. Include:

- outcome and honest status;
- requirement and acceptance IDs addressed;
- exact files changed and firmware line delta;
- direct explanation of why the existing render gate produces one call only
  for resolved `FULFILLED`/`DECLINED` dark;
- host, sanitizer, ESP-IDF, linked-symbol, whitespace, repository, generated-
  file, and non-disclosing security results;
- checks not run, especially all physical and electrical measurements;
- remaining gaps and any assumption; and
- final path, branch, origin, empty-index status, and complete dirty-tree list.

Do not stage, commit, push, create a PR, invoke Gemini/Antigravity, or imply a
manual handoff occurred. Stop with that same concise structured handoff for the
user to carry back to the Sol Ultra orchestrator.

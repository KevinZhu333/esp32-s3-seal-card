# Milestone-two implementation result

## Outcome

**Implemented / Unverified.** The bounded M2 terminal-output action is
implemented with no adjacent power feature. Inspection, unchanged host tests,
sanitizers, and a clean ESP-IDF build pass. No hardware action or electrical
measurement was performed, so this result does not claim electrical dark,
panel-off, sleep, rail-off, or lower power.

## Scope and traceability

The result addresses DEC-014–DEC-020, P-005, PWR-001–PWR-005, ARCH-003,
ARCH-007–ARCH-008, SEC-001–SEC-004, VER-001, VER-004–VER-008, and
AC-M2-01–AC-M2-05. AC-M2-03 and AC-M2-04 remain unexecuted physical gates;
AC-M2-05 therefore caps status at `Implemented / Unverified`.

Files changed by this implementation session:

- `main/main.c`: 5 production lines added, 0 deleted; the only firmware change.
- `docs/design.md`: actual M2 architecture, checks, status, and gaps.
- `docs/handoffs/implementation-result.md`: replaced with this concise M2
  handoff.

The pre-existing orchestrator governance candidate was preserved. No test,
domain, controller, interface, manifest, lock, partition, defaults, build
structure, or toolchain file changed.

## Mechanism and exactly-once basis

`render_snapshot()` already runs only when `ui_timer_callback()` detects a
presentation change (or a new offer generation). Its existing `DARK` case first
renders opaque black, then directly calls `bsp_display_backlight_off()` only
when the snapshot state is `FULFILLED` or `DECLINED`. The BSP return is checked
in that expression; failure emits one fixed non-private error and has no retry,
restart, recovery, or domain effect.

Initial `DRAFT`/`READY` dark never crosses the presentation-change gate.
`ABORTED` crosses it but fails the resolved-state predicate, and the following
requeue remains dark. `DECLINED` crosses once from `OFFER` to `DARK`.
`FULFILLED` crosses once from `SEALED` to `DARK`, including a delayed first drain
that projects an expired sealed snapshot directly as dark. After rendering,
the existing gate records `DARK`, so later polls cannot repeat the call. No new
flag, field, state, event, effect, helper, task, queue, timer, manager, callback,
interface, mock, or wake path was added.

## Verification results

- Strict host suite: fresh `/private/tmp/seal-card-m2-host.ljMoci`; configure,
  clean build, and CTest passed 1/1 with unchanged tests.
- ASan/UBSan suite: fresh
  `/private/tmp/seal-card-m2-sanitizer.b6TgWf`; configure, clean build, and CTest
  passed 1/1 with unchanged tests and no sanitizer diagnostic.
- ESP-IDF: the requested `fullclean` and clean build passed with ESP-IDF 6.0.2,
  managed Waveshare BSP 3.0.0, and LVGL 9.5.0. A first sandboxed configure was
  denied access to the macOS process list; its ignored partial `build/` was
  inspected and recoverably moved to
  `/private/tmp/seal-card-m2-failed-build.ugP9W3/build` before the successful
  clean rerun outside the sandbox.
- Linked symbol: ELF `nm` reports `4200b9fc T
  bsp_display_backlight_off`; the map shows `main.c.obj` pulls it from the
  managed Waveshare BSP.
- Component/configuration: `dependencies.lock`, `main/idf_component.yml`,
  `sdkconfig.defaults`, `partitions.csv`, and both CMake files are unchanged.
- Whitespace: tracked and per-untracked-file checks pass without diagnostics.
- Repository/generated-file inspection: the only generated project outputs are
  ignored `build/`, `managed_components/`, and `sdkconfig`; none is tracked or
  included in the candidate.
- Non-disclosing hygiene scan: no candidate credential, token, private
  endpoint, generated `sdkconfig`, forbidden-project material, or excluded M2
  mechanism was found.

## Checks not run and remaining gaps

No flash, erase, repartition, port selection, device connection, serial monitor,
Gemini/Antigravity review, commit, push, or PR occurred. AC-M2-03 physical
presentation, every physical timing/gesture boundary, and AC-M2-04 external
three-by-three board-input measurement were not run. The BSP call is only a
brightness-zero request; source, tests, linking, and compilation are not display
or power evidence.

Reset or power cycle is assumed to use the existing BSP startup brightness
initialization; the application adds no backlight-on or wake call. The
implementor found a pre-existing governance mismatch for orchestrator
adjudication: `dependencies.lock` and the clean build resolve transitive
`espressif/esp_lcd_co5300` 2.1.0, while the uncommitted `docs/upstream.md`
candidate said 1.0.1. This did not change the required BSP 3.0.0/LVGL 9.5.0
pins or public-call availability, and the implementor did not edit that file.

## Orchestrator pre-review reconciliation

After this handoff, the orchestrator independently checked the tracked lock at
`dependencies.lock:46-59`, the resolved managed component manifest, and the
successful build tree. All identify `espressif/esp_lcd_co5300` 2.1.0. The
orchestrator corrected only that factual version in `docs/upstream.md`; no
firmware, test, dependency, lock, configuration, or build input changed.

## Final repository state

- Path: `/Users/starspulse/myProject4`
- Branch: `codex/m2-electrical-dark`
- Origin fetch/push:
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git`
- Index: empty; nothing staged
- Complete dirty-tree list:
  - modified `docs/design.md`
  - modified `docs/handoffs/implementation-result.md`
  - modified `docs/handoffs/implementor-prompt.md`
  - modified `docs/idea.md`
  - modified `docs/spec.md`
  - modified `docs/upstream.md`
  - modified `main/main.c`
  - untracked `docs/handoffs/m2-decision-draft.md`

No manual handoff is implied; this result is ready for the user to carry back
to the Sol Ultra orchestrator.

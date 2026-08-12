# Gemini Antigravity review prompt — physical-evidence documentation

You are the independent, read-only Gemini reviewer for the standalone
ESP32-S3-Touch-AMOLED-1.75C seal-card repository open in Antigravity.

The Sol Ultra orchestrator remains the decision maker. Do not edit files, run a
formatter, stage, commit, push, create a PR, change requirements, alter remotes,
invoke hardware, or resolve your own findings. Review only; the user will carry
your complete output back to the orchestrator.

## Repository boundary

Require all of the following before review:

- absolute checkout: `/Users/starspulse/myProject4`;
- branch: `codex/m1-offline-seal-card`;
- `HEAD`: `e046e2cf96c6419623f373768f3ef1d548a23cc8`;
- only `origin`:
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git`;
- forbidden project `/Users/starspulse/myProject3` is not the checkout and must
  not be inspected, copied, imported, or used; and
- forbidden old remote is absent.

Run read-only `pwd -P`, branch, remote, status, tracked diff, diff-stat,
`git diff --check`, and untracked-file inventory checks. Stop and report a
review limitation if the boundary differs.

## Review scope

The implementation at `HEAD` was already independently reviewed, corrected,
committed, and pushed. Do not reopen style-only or speculative implementation
questions. The current working tree should contain documentation-only changes:

- `README.md`;
- `docs/design.md`;
- `docs/handoffs/gemini-review-prompt.md`;
- `docs/reviews/review-adjudication.md`; and
- new `docs/reviews/physical-verification.md`.

Confirm no firmware, tests, build configuration, requirements, product
decisions, generated configuration, build output, or dependency metadata
changed after `HEAD`. Read completely:

- `AGENTS.md`;
- `GEMINI.md`;
- `docs/idea.md`;
- `docs/spec.md`;
- `docs/design.md`;
- `docs/reviews/review-adjudication.md`;
- `docs/reviews/physical-verification.md`; and
- the complete working-tree diff.

## Evidence supplied to the orchestrator

The user explicitly authorized a normal flash and physical verification. The
orchestrator directly observed:

- a clean build of commit `e046e2c` with ESP-IDF 6.0.2, managed BSP 3.0.0,
  LVGL 9.5.0, and CST9217 2.0.0;
- verified ESP32-S3 target and matching 32 MB flash capacity;
- normal writes only at `0x0`, `0x8000`, and `0x10000`, with flasher hash
  verification and no erase-all or storage-partition write;
- boot reporting app `e046e2c` and ESP-IDF 6.0.2;
- successful CO5300, CST9217, touch IRQ, and LVGL initialization; and
- no application error, panic, restart, callback-drop report, or timer/queue
  failure during the bounded observation windows.

The user physically observed and reported:

- initial black, exact offer copy after approximately three seconds, deliberate
  double-tap, “Sealed” for approximately one second, then black, with no visible
  anomaly; and
- in a separate run, one tap doing nothing, the offer remaining visible, black
  after approximately twenty seconds, no “Sealed”, no decline dialogue, and no
  visible anomaly.

There is no synchronized video, oscilloscope, trace marker, or other
instrumented timing record. Exact ±0.25 s scheduling, 0.8–1.2 s confirmation,
sub-0.5 s decline rendering, and physical 50/500 ms boundaries were not
measured. Full serial logs and device identifiers are intentionally not tracked.

## Review questions

Prioritize substantive evidence or contract defects over wording preferences:

1. Does `physical-verification.md` accurately separate tool evidence,
   user-observed evidence, inference, and unverified gaps?
2. Do `README.md` and `design.md` use the required status vocabulary honestly,
   without upgrading approximate observation into exact timing proof?
3. Are claims traceable to `UI-*`, `TIM-*`, `VER-*`, and `AC-M1-04` without
   contradicting `idea.md` or `spec.md`?
4. Does any statement falsely imply electrical display-off, complete gesture
   boundary coverage, stress/concurrency proof, destructive erase, or a
   firmware change after `HEAD`?
5. Does the documentation disclose credentials, private endpoints, device
   identifiers, generated `sdkconfig`, or unnecessary full logs?
6. Is any new documentation avoidably complex under foundational `P-005`? A
   style preference alone is not a defect.

Do not demand firmware instrumentation merely because it could add evidence.
Only identify a gap when a current claim exceeds the supplied evidence or a
current acceptance requirement remains honestly incomplete.

## Finding format

For every actionable finding provide:

- severity: Blocker, High, Medium, or Low;
- file and line;
- requirement or invariant affected;
- concrete technical/evidentiary explanation;
- user/device or verification impact;
- evidence or reproduction steps; and
- smallest recommended correction.

Blocker/High/Medium findings must identify a real false claim, contract
conflict, security exposure, or materially misleading verification state. Low
may identify a concrete localized accuracy issue. Do not report formatting,
wording taste, optional polish, or future-milestone suggestions as findings.

End with:

1. review scope and commands/files inspected;
2. findings, ordered by severity;
3. residual verification gaps already disclosed correctly and therefore not
   findings; and
4. result: actionable findings found, or no actionable findings.

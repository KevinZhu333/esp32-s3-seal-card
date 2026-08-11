# Sol Extra High correction prompt — precommit whitespace only

You are the same manually opened Sol Extra High implementation session for the
standalone ESP32-S3 seal-card project. Work directly in the existing checkout;
do not create a worktree or another task.

Use:

- model: `gpt-5.6-sol`
- reasoning: `xhigh` (Extra High)
- project path: `/Users/starspulse/myProject4`
- required branch: `codex/m1-offline-seal-card`

The Sol Ultra orchestrator remains the decision-making center. The user already
approved the milestone commit and feature-branch push, but the orchestrator
paused before committing because a staged-inclusive `git diff --check` exposed
whitespace errors that earlier checks missed while the new files were
untracked. Make only the mechanical correction below, then stop for manual
return to the orchestrator. Do not commit, push, stage, create a pull request,
invoke Gemini, or perform any hardware action.

## 1. Mandatory preflight before any write

1. Print `pwd -P`; require exactly `/Users/starspulse/myProject4` and confirm it
   is not `/Users/starspulse/myProject3` or a child of that forbidden project.
2. Run and inspect:
   - `git branch --show-current`
   - `git remote -v`
   - `git status --short --branch`
   - `git diff --stat`
   - `git ls-files --others --exclude-standard`
3. Require branch `codex/m1-offline-seal-card` and the only `origin` to be
   `https://github.com/KevinZhu333/esp32-s3-seal-card.git` for fetch and push.
   Confirm the forbidden old remote is absent.
4. Confirm nothing is staged. The reviewed milestone implementation and
   orchestrator documents are intentionally dirty; preserve all existing work.
   Stop if anything outside that known candidate is present.
5. Read `AGENTS.md`, this prompt, and the latest precommit note in
   `docs/reviews/review-adjudication.md`. Do not change requirements, product
   decisions, architecture, behavior, branches, remotes, Git configuration,
   operator/network settings, or toolchains.

## 2. Exact correction

Remove only the redundant blank line at EOF from these seven files so each ends
with exactly one LF after its last content line:

- `main/CMakeLists.txt`
- `main/idf_component.yml`
- `main/seal_domain.c`
- `main/seal_domain.h`
- `main/seal_runtime.h`
- `sdkconfig.defaults`
- `tests/CMakeLists.txt`

Do not change any content line, token, indentation, behavior, configuration,
test, comment, or other file for this correction. In particular, do not perform
general formatting or cleanup. This is not authorization to revisit reviewed
firmware or tests.

Afterward, append a short precommit-correction addendum to
`docs/handoffs/implementation-result.md` stating the exact seven files changed,
that only redundant final blank lines were removed, and the verification below.
The addendum itself must have no trailing whitespace or extra blank line at EOF.
Do not edit `docs/design.md`; architecture and implementation status did not
change.

## 3. Verification

1. Inspect each of the seven files and prove its only change in this cycle was
   removal of one final blank line.
2. Run `git diff --check`; it must produce no diagnostics for tracked changes.
3. Because ordinary `git diff --check` omits untracked files, run
   `git diff --no-index --check /dev/null <file>` separately for every path from
   `git ls-files --others --exclude-standard`. For a clean new text file, exit
   status 1 merely means it differs from `/dev/null`; output must be empty.
   Treat any whitespace diagnostic or exit status greater than 1 as failure.
4. Run a non-disclosing credential/private-endpoint and forbidden-path scan over
   the candidate, and inspect ignored/generated files. Do not print secrets.
5. Run `git status --short --branch` and confirm nothing is staged and the
   remote is unchanged.

Do not rerun the host, sanitizer, or ESP-IDF builds solely for removal of blank
lines; the compiled tokens and behavior are unchanged, and the existing clean
build/test evidence remains applicable. Do not flash, erase, repartition,
connect to a device, or open a serial monitor.

Stop with a concise structured handoff containing: outcome and honest
`Implemented / Unverified` status; exact files changed; whitespace checks and
their results; security/generated-file inspection; checks intentionally not
rerun and why; remaining physical gaps; and final Git status. Do not imply that
the orchestrator has committed or pushed.
